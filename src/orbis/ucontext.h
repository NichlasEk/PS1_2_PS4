// Cooperative guest threads used by bios.cpp. Every switch runs on one host
// thread. A fresh context enters through the SysV x86-64 stack trampoline.
#pragma once
#include <setjmp.h>
#include <stddef.h>
#include <stdlib.h>

struct PsxContext {
    struct { void* ss_sp; size_t ss_size; } uc_stack;
    PsxContext* uc_link;
    jmp_buf resume;
    void (*entry)();
};
#define ucontext_t PsxContext
#define getcontext psx_context_init
#define makecontext psx_context_make
#define swapcontext psx_context_swap
#define setcontext psx_context_enter

extern "C" [[noreturn]] void psx_enter_stack(void* top, void (*entry)());
inline void psx_context_init(PsxContext* ctx) { ctx->entry = nullptr; }
inline void psx_context_make(PsxContext* ctx, void (*entry)(), int argc) {
    if (argc != 0) abort();
    ctx->entry = entry;
}
[[noreturn]] inline void psx_context_enter(PsxContext* ctx) {
    if (ctx->entry) {
        auto entry = ctx->entry;
        ctx->entry = nullptr;
        psx_enter_stack(static_cast<char*>(ctx->uc_stack.ss_sp) + ctx->uc_stack.ss_size, entry);
    }
    longjmp(ctx->resume, 1);
}
__attribute__((noinline)) inline void psx_context_swap(PsxContext* from, PsxContext* to) {
    if (setjmp(from->resume) == 0) psx_context_enter(to);
}
