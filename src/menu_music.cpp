#include "menu_music.h"
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cstring>

namespace {
constexpr unsigned group_bytes = 18 * 128;
uint8_t* bank;
uint32_t first_lba, packets;
constexpr uint32_t stopped = UINT32_MAX;
// Only the CD thread writes commands. A new generation also identifies a seek to the same LBA.
std::atomic<uint64_t> command{stopped};
uint32_t generation, last_lba = stopped;
std::atomic<uint32_t> matrix{0x80000080u}, gain{};

void publish(uint32_t packet) {
    command.store((uint64_t(++generation) << 32) | packet, std::memory_order_release);
}

// Audio-thread state. Channel 0 of MUSIC1.XA contains 2016 stereo frames per packet.
XaDecoder decoder;
XaFrame decoded[2016], a{}, b{};
unsigned next_packet, pos = 2016, phase;
XaFrame next_sample() {
    if (pos == 2016) {
        if (next_packet == packets) { next_packet = 0; decoder = {}; }
        decoder.decode(bank + size_t(next_packet++) * group_bytes, 1, decoded);
        pos = 0;
    }
    return decoded[pos++];
}
}

void menu_music_init(FILE* log, const char* path) {
    FILE* f = std::fopen(path, "rb");
    if (!f) return;
    uint32_t header[2];
    if (std::fread(header,sizeof(header),1,f) == 1 && header[1] && header[1] <= 16000) {
        const size_t bytes = size_t(header[1]) * group_bytes;
        bank = static_cast<uint8_t*>(std::malloc(bytes));
        if (bank && std::fread(bank,1,bytes,f) == bytes && std::fgetc(f) == EOF) {
            first_lba = header[0];
            packets = header[1];
        } else { std::free(bank); bank = nullptr; }
    }
    std::fclose(f);
    std::fprintf(log,"Menu XA packets=%u input_hz=37800 output_hz=48000\n",packets);
    std::fflush(log);
}

void menu_music_stop() {
    if (last_lba != stopped) publish(stopped);
    last_lba = stopped;
}

bool menu_music_sector(uint32_t lba, const uint8_t* sector) {
    const uint32_t offset = lba - first_lba;
    if (!bank || lba < first_lba || offset%8 || offset/8 >= packets ||
        sector[16] != 1 || sector[17] != 0 || sector[19] != 1) {
        menu_music_stop();
        return false;
    }
    if (last_lba == stopped || lba != last_lba + 8) publish(offset/8);
    last_lba = lba;
    return true;
}

void menu_music_matrix(const int* v, bool mute) {
    matrix.store(mute ? 0u : (uint32_t(v[0]) | uint32_t(v[1])<<8 |
                 uint32_t(v[2])<<16 | uint32_t(v[3])<<24), std::memory_order_relaxed);
}

void menu_music_gain(int l, int r) {
    gain.store(uint16_t(l) | uint32_t(uint16_t(r)) << 16, std::memory_order_relaxed);
}

unsigned menu_music_mix(XaFrame* out, unsigned frames) {
    static uint64_t active = stopped;
    const auto requested = command.load(std::memory_order_acquire);
    if (uint32_t(requested) == stopped) return 0;
    if (requested != active) {
        active = requested;
        next_packet = uint32_t(requested);
        pos = 2016;
        phase = 0;
        decoder = {};
        a = next_sample();
        b = next_sample();
    }
    const uint32_t m = matrix.load(std::memory_order_relaxed);
    const uint32_t vol = gain.load(std::memory_order_relaxed);
    for (unsigned i=0; i<frames; ++i) {
        const int l = a.left + (b.left-a.left)*int(phase)/80;
        const int r = a.right + (b.right-a.right)*int(phase)/80;
        const int ml = std::clamp((l*int(m&255) + r*int((m>>16)&255))/128,-32768,32767);
        const int mr = std::clamp((l*int((m>>8)&255) + r*int(m>>24))/128,-32768,32767);
        out[i].left = std::clamp(out[i].left + ((ml * int16_t(vol)) >> 15),-32768,32767);
        out[i].right = std::clamp(out[i].right + ((mr * int16_t(vol>>16)) >> 15),-32768,32767);
        phase += 63;
        if (phase >= 80) { phase -= 80; a = b; b = next_sample(); }
    }
    return frames;
}
