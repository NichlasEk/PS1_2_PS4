#include "xa_audio.h"
#include "xa_decode.h"
#ifdef WORMS_MENU_MUSIC
#include "menu_music.h"
#endif
#include <algorithm>
#include <array>

namespace {
XaDecoder decoder;
constexpr unsigned capacity = 16384;
std::array<XaFrame, capacity> pcm{};
unsigned head, count, phase, step;
int stream = -1;
std::array<int, 4> pending{128, 0, 0, 128}, volume = pending;
bool muted, adpcm_muted;


}

void xa_reset() {
    head = count = phase = 0;
    stream = -1;
    decoder = {};
}

static void publish_cd_volume() {
#ifdef WORMS_MENU_MUSIC
    menu_music_matrix(volume.data(), muted || adpcm_muted);
#endif
}

void xa_mute(bool value) { muted = value; publish_cd_volume(); }

void xa_volume(unsigned idx, unsigned reg, uint8_t value) {
    if (idx == 2 && reg == 2) pending[0] = value;
    if (idx == 2 && reg == 3) pending[1] = value;
    if (idx == 3 && reg == 1) pending[3] = value;
    if (idx == 3 && reg == 2) pending[2] = value;
    if (idx == 3 && reg == 3) {
        adpcm_muted = value & 1;
        if (value & 0x20) volume = pending;
        publish_cd_volume();
    }
}

void xa_sector(const uint8_t* s) {
    const int id = (s[16] << 16) | (s[17] << 8) | s[19];
    if (id != stream) { xa_reset(); stream = id; }
    step = s[19] & 4 ? 3 : 6;
    XaFrame samples[4032];
    const int n = decoder.decode(s + 24, s[19], samples);
    for (int i = 0; i < n; ++i) {
        if (count == capacity) { head = (head+1)%capacity; --count; }
        pcm[(head+count)%capacity] = samples[i];
        ++count;
    }
}

void xa_sample(int& left, int& right) {
    left = right = 0;
    if (!count) return;
    XaFrame a = pcm[head], b = count > 1 ? pcm[(head+1)%capacity] : a;
    int l = (a.left*int(7-phase) + b.left*int(phase))/7;
    int r = (a.right*int(7-phase) + b.right*int(phase))/7;
    if (!muted && !adpcm_muted) {
        left = std::clamp((l*volume[0]+r*volume[2])/128,-32768,32767);
        right = std::clamp((l*volume[1]+r*volume[3])/128,-32768,32767);
    }
    phase += step;
    if (phase >= 7) { phase -= 7; head = (head+1)%capacity; --count; }
}
