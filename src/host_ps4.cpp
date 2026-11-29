#include "runtime.h"
#include <SDL2/SDL.h>
#include <orbis/Pad.h>
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>
#include <orbis/UserService.h>

extern FILE* ps4_diagnostics;
int ps4_audio_queue_depth();
void ps4_audio_init(FILE* log);
int ps4_audio_peak(unsigned& silent_frames, unsigned& lost_frames, unsigned& menu_frames);

namespace {
int output_width, output_height, image_width;
SDL_Renderer* renderer;
SDL_Texture* texture;
SDL_Rect destination{};
std::vector<int> columns;
std::vector<uint32_t> line;
constexpr int buffer_count = 3;
void* buffers[buffer_count]{};
std::vector<uint8_t> last_image;
int last_w, last_h;
bool last_enabled, last_rgb24;
int video = -1;
int64_t flips;
uint64_t interval_start, present_us, pace_us, deadline;
int displayed;
int source_width;
int pad = -1;
OrbisPadData pad_data{};
int frame;
}

bool g_turbo = false;
int g_max_frames = 0, g_log_from = 0;
int host_frame_number() { return frame; }
// Desktop command-line diagnostics are unused by the console launcher.
void host_log_set(bool) {}
void host_set_screenshots(const std::vector<int>&, const std::string&) {}
void host_set_script(const std::string&) {}

bool host_init(const char* title, bool) {
    if (SDL_Init(0) < 0)
        return false;
    sceUserServiceInitialize(nullptr);
    scePadInit();
    int32_t user;
    if (sceUserServiceGetInitialUser(&user) == 0) pad = scePadOpen(user, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
    FILE* log = ps4_diagnostics ? ps4_diagnostics : stderr;
    video = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, nullptr);
    bool direct = false;
    if (video >= 0) {
        OrbisVideoOutResolutionStatus mode{};
        int result = sceVideoOutGetResolutionStatus(video, &mode);
        fprintf(log, "VideoOut resolution rc=%08x mode=%ux%u\n", unsigned(result), mode.width, mode.height);
        if (result == 0 && mode.width && mode.height && mode.width <= 4096 && mode.height <= 2160) {
            output_width = mode.width;
            output_height = mode.height;
            constexpr size_t alignment = 1u << 20;
            const size_t stride = (size_t(output_width) * output_height * 4 + alignment - 1) & ~(alignment - 1);
            off_t backing;
            result = sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), stride * buffer_count,
                        alignment, ORBIS_KERNEL_WC_GARLIC, &backing);
            fprintf(log, "VideoOut allocate rc=%08x\n", unsigned(result));
            if (result == 0) {
                result = sceKernelMapNamedDirectMemory(&buffers[0], stride * buffer_count,
                    ORBIS_KERNEL_PROT_CPU_RW | ORBIS_KERNEL_PROT_GPU_RW, 0, backing, alignment, "PS1 display");
                fprintf(log, "VideoOut map rc=%08x\n", unsigned(result));
                if (result == 0) {
                    for (int i = 1; i < buffer_count; ++i)
                        buffers[i] = static_cast<uint8_t*>(buffers[0]) + i * stride;
                    memset(buffers[0], 0, stride * buffer_count);
                    OrbisVideoOutBufferAttribute attr{};
                    sceVideoOutSetBufferAttribute(&attr, ORBIS_VIDEO_OUT_PIXEL_FORMAT_A8B8G8R8_SRGB,
                        ORBIS_VIDEO_OUT_TILING_MODE_LINEAR, ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9,
                        output_width, output_height, output_width);
                    result = sceVideoOutRegisterBuffers(video, 0, buffers, buffer_count, &attr);
                    fprintf(log, "VideoOut register rc=%08x\n", unsigned(result));
                    direct = result == 0;
                    if (!direct) sceKernelMunmap(buffers[0], stride * buffer_count);
                }
                if (!direct) sceKernelReleaseDirectMemory(backing, stride * buffer_count);
            }
        }
        if (!direct) sceVideoOutClose(video);
    } else {
        fprintf(log, "VideoOut open rc=%08x\n", unsigned(video));
    }
    fflush(log);
    if (!direct) {
        SDL_DisplayMode mode{};
        if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0 || SDL_GetCurrentDisplayMode(0, &mode) < 0)
            fatal("SDL video startup: %s", SDL_GetError());
        auto* window = SDL_CreateWindow(title, 0, 0, mode.w, mode.h, 0);
        if (!window || !(renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE)))
            fatal("SDL window or renderer: %s", SDL_GetError());
        output_width = 960;
        output_height = 720;
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING,
                                    output_width, output_height);
        if (!texture) fatal("SDL texture: %s", SDL_GetError());
        const int dw = std::min(mode.w, mode.h * 4 / 3);
        destination = {(mode.w - dw) / 2, (mode.h - dw * 3 / 4) / 2, dw, dw * 3 / 4};
    }
    fprintf(log, "Display path=%s\n", direct ? "VideoOut" : "SDL");
    fflush(log);
    image_width = std::min(output_width, output_height * 4 / 3);
    columns.resize(image_width);
    line.resize(image_width);
    interval_start = sceKernelGetProcessTime();
    ps4_audio_init(log);
    return true;
}
uint16_t host_pad_state(int port, bool) {
    if (port != 0 || !pad_data.connected) return 0xffff;
    // Orbis uses the PS1 digital bit positions for L3 through Square.
    uint16_t pressed = pad_data.buttons & 0xfffe;
    if (pad_data.buttons & ORBIS_PAD_BUTTON_TOUCH_PAD) pressed |= 1;
#ifdef WORMS_PAD
    // Worms uses Select for its weapon panel. Give that action a physical stick click too.
    if (pad_data.buttons & ORBIS_PAD_BUTTON_R3)
        pressed = (pressed & ~ORBIS_PAD_BUTTON_R3) | 1;
#endif
    return static_cast<uint16_t>(~pressed);
}
void host_pad_sticks(uint8_t out[4]) {
    if (!pad_data.connected) {
        std::fill_n(out, 4, 128);
        return;
    }
    out[0] = pad_data.rightStick.x;
    out[1] = pad_data.rightStick.y;
    out[2] = pad_data.leftStick.x;
    out[3] = pad_data.leftStick.y;
}
void host_pad_rumble(int, int) {}

static bool present_frame(bool force = false) {
    int x, y, w, h;
    bool enabled, rgb24;
    gpu_display_info(&x, &y, &w, &h, &enabled, &rgb24);
    if (w <= 0 || h <= 0) return false;
    const int index = flips % buffer_count;
    if (!texture && flips >= buffer_count) {
        OrbisVideoOutFlipStatus status{};
        if (sceVideoOutGetFlipStatus(video, &status) < 0) fatal("VideoOut status failed");
        if (status.flipArg < flips - 1 || status.currentBuffer == index) return false;
    }
    if (!force && texture && frame % 2 == 0) return false;
    // Many menu vblanks scan out the same picture. Compare only visible VRAM,
    // including the wrapped part of a row, before expanding it to 1080p.
    const size_t bytes = size_t(w) * (rgb24 ? 3 : 2);
    const size_t offset = (unsigned(x) * 2) & 2047;
    const size_t first = std::min(bytes, 2048 - offset);
    bool changed = force || w != last_w || h != last_h || enabled != last_enabled || rgb24 != last_rgb24;
    if (enabled && bytes <= 2048) {
        last_image.resize(bytes * h);
        for (int j = 0; j < h; ++j) {
            const auto* row = reinterpret_cast<const uint8_t*>(gpu_vram() + ((y+j)&511)*1024);
            auto* saved = last_image.data() + size_t(j)*bytes;
            if (memcmp(saved, row+offset, first) || memcmp(saved+first, row, bytes-first)) {
                memcpy(saved, row+offset, first);
                memcpy(saved+first, row, bytes-first);
                changed = true;
            }
        }
    } else if (enabled) changed = true;
    if (!changed) return false;
    last_w = w;
    last_h = h;
    last_enabled = enabled;
    last_rgb24 = rgb24;
    if (source_width != w) {
        for (int i = 0; i < image_width; ++i) columns[i] = i * w / image_width;
        source_width = w;
    }
    void* target = buffers[index];
    int pitch = output_width * 4;
    if (texture) {
        if (SDL_LockTexture(texture, nullptr, &target, &pitch) < 0)
            fatal("SDL lock: %s", SDL_GetError());
    }
    int previous = -1;
    auto* dst = static_cast<uint32_t*>(target) + (output_width - image_width) / 2;
    for (int j = 0; j < output_height; ++j, dst += pitch / 4) {
        const int src = (y + j * h / output_height) & 511;
        if (src != previous) {
            const auto* row = gpu_vram() + src * 1024;
            const auto* bytes = reinterpret_cast<const uint8_t*>(row);
            for (int i = 0; i < image_width; ++i) {
                const int col = columns[i];
                uint32_t rgb = 0;
                if (enabled && rgb24) {
                    const int k = x * 2 + col * 3;
                    rgb = bytes[k & 2047] | (bytes[(k+1) & 2047] << 8) | (bytes[(k+2) & 2047] << 16);
                } else if (enabled) {
                    const uint32_t p = row[(x + col) & 1023];
                    rgb = ((p & 31) << 3) | ((p & 992) << 6) | ((p & 31744) << 9);
                }
                line[i] = 0xff000000 | rgb;
            }
            previous = src;
        }
        memcpy(dst, line.data(), line.size() * sizeof(line[0]));
    }
#ifdef RALPH_CHEATS
    if (ralph::menu_open())
        ralph::draw_menu(static_cast<uint32_t*>(target), output_width, output_height, pitch / 4);
#endif
    if (texture) {
        SDL_UnlockTexture(texture);
        SDL_RenderClear(renderer);
        if (SDL_RenderCopy(renderer, texture, nullptr, &destination) < 0)
            fatal("SDL copy: %s", SDL_GetError());
        SDL_RenderPresent(renderer);
        return true;
    }
    if (sceVideoOutSubmitFlip(video, index, ORBIS_VIDEO_OUT_FLIP_VSYNC, ++flips) < 0)
        fatal("VideoOut submit failed");
    return true;
}

void host_frame(Cpu*) {
    ++frame;
    if (pad >= 0 && scePadReadState(pad, &pad_data) < 0) pad_data = {};
#ifdef RALPH_CHEATS
    static unsigned held_on_close;
    held_on_close &= pad_data.buttons;
    pad_data.buttons &= ~held_on_close;
    ralph::menu_input(pad_data.buttons);
    if (ralph::menu_open()) {
        // Pause the guest at vblank while the host continues to poll the pad.
        while (ralph::menu_open()) {
            present_frame(true);
            sceKernelUsleep(33333);
            if (scePadReadState(pad, &pad_data) < 0 || !pad_data.connected)
                pad_data = {};
            ralph::menu_input(pad_data.buttons);
        }
        held_on_close = pad_data.buttons;
        pad_data.buttons = 0;
        last_w = -1;
    }
#endif
    // AudioOut clocks the guest. Keep a few blocks in reserve for expensive draws.
    const auto start = sceKernelGetProcessTime();
    int depth = ps4_audio_queue_depth();
    while (depth > 4096 && sceKernelGetProcessTime() - start < 25000) {
        sceKernelUsleep(1000);
        depth = ps4_audio_queue_depth();
    }
    if (depth < 0 && deadline > start)
        sceKernelUsleep(static_cast<unsigned>(deadline - start));
    const auto ready = sceKernelGetProcessTime();
    if (depth >= 0 || ready > deadline + 16667) deadline = ready;
    deadline += 16666 + (frame % 3 != 0);
    pace_us += ready - start;
    if (depth < 0 || depth >= 2048 || frame % 3 == 0)
        displayed += present_frame();
    const auto now = sceKernelGetProcessTime();
    present_us += now - ready;
    if (frame % 120 == 0) {
        size_t available = 0;
        // The OpenOrbis prototype takes the output pointer as a machine word.
        int result = sceKernelAvailableFlexibleMemorySize(reinterpret_cast<size_t>(&available));
        FILE* report = ps4_diagnostics ? ps4_diagnostics : stderr;
        unsigned silent_frames, lost_frames;
        unsigned menu_frames;
        const int peak = ps4_audio_peak(silent_frames, lost_frames, menu_frames);
        fprintf(report, "frame=%d elapsed_us=%llu present_us=%llu pace_us=%llu displayed=%d audio_peak=%d audio_missing=%u audio_dropped=%u menu_music_frames=%u flex_free_bytes=%lld\n",
                frame, (unsigned long long)(now - interval_start), (unsigned long long)present_us,
                (unsigned long long)pace_us, displayed, peak, silent_frames, lost_frames, menu_frames, result < 0 ? -1LL : (long long)available);
        fflush(report);
        interval_start = now;
        present_us = pace_us = 0;
        displayed = 0;
    }
}
