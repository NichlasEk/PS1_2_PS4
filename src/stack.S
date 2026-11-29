.text
.globl psx_enter_stack
.type psx_enter_stack,@function
psx_enter_stack:
    movq %rdi, %rsp
    andq $-16, %rsp
    call *%rsi
    call abort
    ud2
.section .note.GNU-stack,"",@progbits
