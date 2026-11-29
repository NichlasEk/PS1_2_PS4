#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <orbis/AudioOut.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>

#include "xa_decode.h"
#ifdef WORMS_MENU_MUSIC
#include "menu_music.h"
#endif

namespace {
using Stereo = XaFrame;
constexpr unsigned capacity = 8192, block = 512;
Stereo ring[capacity];
std::atomic<unsigned> written{}, consumed{};
std::atomic<int> peak{};
int port = -1;
FILE* report;
std::atomic<unsigned> missing{}, dropped{}, music_frames{};

// The game produces 44.1 kHz in guest time. AudioOut consumes 48 kHz in real time.
// Adjust the conversion rate gradually as the queued duration changes.
unsigned fill(Stereo (&out)[block]) {
    constexpr unsigned target = 4096;
    static bool primed;
    static unsigned fraction;
    constexpr double nominal = 44100.0 / 48000;
    static unsigned previous_end;
    static double input_per_output = nominal;
    static int fade;
    unsigned start = consumed.load(std::memory_order_relaxed);
    const unsigned end = written.load(std::memory_order_acquire);
    const unsigned available = end - start;
    // Observe actual incoming samples per hardware block, including slow game frames.
    // Averaging over ~170 ms keeps individual SPU/CPU scheduling bursts out of the pitch.
    const double arrival = double(end - previous_end) / block;
    previous_end = end;
    input_per_output += (arrival - input_per_output) / 16;
    if (!primed && available >= target) {
        primed = true;
        fade = 0;
    }
    unsigned n = 0;
    if (primed) {
        // Drain modest excess or replenish a deficit over the next 32 blocks.
        const double desired = input_per_output + (double(available) - target) / (32 * block);
        // React immediately when the remaining queue would run dry within three
        // hardware blocks. A genuine producer stall still drains and is counted.
        const double reserve_limit = double(available) / (3 * block);
        const double rate = std::clamp(std::min(desired, reserve_limit), nominal * 0.25, nominal * 1.08);
        const unsigned step = unsigned(65536 * rate);
        unsigned used = 0;
        for (; n < block && used + 1 < available; ++n) {
            const Stereo a = ring[(start + used) % capacity], b = ring[(start + used + 1) % capacity];
            fade = std::min(fade + 1, 64);
            auto sample = [&](int x, int y) {
                return int16_t((x + int((int64_t(y-x)*fraction) >> 16)) * fade / 64);
            };
            out[n] = {sample(a.left,b.left), sample(a.right,b.right)};
            fraction += step;
            used += fraction >> 16;
            fraction &= 65535;
        }
        consumed.store(start + used, std::memory_order_release);
        if (n < block) {
            primed = false;
            unsigned ramp = std::min(n, 64u);
            for (unsigned i = 0; i < ramp; ++i) {
                auto& v = out[n-1-i];
                v = {int16_t(v.left * int(i) / int(ramp)), int16_t(v.right * int(i) / int(ramp))};
            }
        }
    }
    std::fill(out+n, out+block, Stereo{});
    missing.fetch_add(block-n, std::memory_order_relaxed);
    return n;
}

void* play(void*) {
    alignas(64) Stereo pcm[block];
    for (;;) {
        const unsigned n = fill(pcm);
        unsigned music = 0;
#ifdef WORMS_MENU_MUSIC
        music = menu_music_mix(pcm, block);
#endif
        const int rc = sceAudioOutOutput(port, pcm);
        if (rc < 0) {
            std::fprintf(report, "AudioOut output error=%08x\n", unsigned(rc));
            std::fflush(report);
            return nullptr;
        }
        music_frames.fetch_add(music, std::memory_order_relaxed);
        int level = 0;
        for (unsigned i = 0; i < std::max(n, music); ++i)
            level = std::max({level, std::abs(int(pcm[i].left)), std::abs(int(pcm[i].right))});
        // Only the consumer raises the peak. The game thread periodically resets it.
        int old = peak.load(std::memory_order_relaxed);
        while (old < level && !peak.compare_exchange_weak(old, level)) {}
    }
}
}

void ps4_audio_init(FILE* log) {
    report = log;
#ifdef WORMS_MENU_MUSIC
    menu_music_init(log, "/app0/menu.xa");
#endif
    const int init = sceAudioOutInit();
    port = sceAudioOutOpen(ORBIS_USER_SERVICE_USER_ID_SYSTEM, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN,
                           0, block, 48000, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
    OrbisPthread thread{};
    int rc = port < 0 ? port : scePthreadCreate(&thread, nullptr, play, nullptr, "Worms audio");
    if (rc == 0) scePthreadDetach(thread);
    else if (port >= 0) { sceAudioOutClose(port); port = -1; }
    std::fprintf(log, "AudioOut init=%08x playback=%08x\n", unsigned(init), unsigned(rc));
    std::fflush(log);
}

int ps4_audio_peak(unsigned& silent_frames, unsigned& lost_frames, unsigned& menu_frames) {
    menu_frames = music_frames.exchange(0);
    silent_frames = missing.exchange(0);
    lost_frames = dropped.exchange(0);
    return peak.exchange(0);
}

void host_audio_push(const int16_t* data, int frames) {
    if (port < 0) return;
    unsigned end = written.load(std::memory_order_relaxed);
    const unsigned free = capacity - (end - consumed.load(std::memory_order_acquire));
    const unsigned accepted = std::min(unsigned(frames), free);
    for (unsigned i = 0; i < accepted; ++i)
        ring[(end+i) % capacity] = {data[i*2], data[i*2+1]};
    written.store(end+accepted, std::memory_order_release);
    if (accepted < unsigned(frames)) dropped.fetch_add(frames-accepted, std::memory_order_relaxed);
}
