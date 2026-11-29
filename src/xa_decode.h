#pragma once
#include <cstdint>

struct XaFrame { int16_t left, right; };
struct XaDecoder {
    int decode(const uint8_t* groups, uint8_t coding, XaFrame* output);
private:
    int history[2][2]{};
    int sample(int value, int param, int channel);
};
