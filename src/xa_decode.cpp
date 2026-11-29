#include "xa_decode.h"
#include <algorithm>

int XaDecoder::sample(int value, int param, int ch) {
    constexpr int pos[] = {0,60,115,98}, neg[] = {0,0,-52,-55};
    int shift = param & 15, filter = param >> 4;
    int sample = value >> (shift > 12 ? 9 : shift);
    if (filter < 4) sample += (history[ch][0] * pos[filter] >> 6) + (history[ch][1] * neg[filter] >> 6);
    sample = std::clamp(sample, -32768, 32767);
    history[ch][1] = history[ch][0];
    history[ch][0] = sample;
    return sample;
}

int XaDecoder::decode(const uint8_t* data, uint8_t coding, XaFrame* output) {
    XaFrame* samples = output;
    const bool stereo = coding & 1, eight = coding & 16;
    const int units = eight ? 4 : 8;
    for (int g = 0; g < 18; ++g) {
        const uint8_t* group = data + 128 * g;
        for (int u = 0; u < units; ++u) {
            for (int i = 0; i < 28; ++i) {
                const int byte = group[16 + 4*i + (eight ? u : u/2)];
                const int nibble = (byte >> (4*(u%2))) & 15;
                const int value = eight ? int(int8_t(byte)) * 256 : ((nibble ^ 8) - 8) * 4096;
                const int channel = stereo ? u%2 : 0;
                const int value_out = sample(value, group[4+u], channel);
                XaFrame& f = samples[(stereo ? u/2 : u)*28+i];
                if (!channel) f.left = value_out;
                if (channel || !stereo) f.right = value_out;
            }
        }
        samples += units * 28 / (stereo ? 2 : 1);
    }
    return int(samples - output);
}
