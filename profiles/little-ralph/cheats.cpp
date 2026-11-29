#include "cheats.h"
#include "psxrt.h"
#include <algorithm>
#include <cstdio>
#include <orbis/Pad.h>
#include <stb/stb_easy_font.h>

namespace ralph {
bool no_damage;
static bool open;
static unsigned previous;
static int selected;
static constexpr unsigned lives = 0xb9c18;

bool menu_open() { return open; }

void menu_input(uint32_t buttons) {
    constexpr unsigned chord = ORBIS_PAD_BUTTON_L3 | ORBIS_PAD_BUTTON_R3;
    const unsigned pressed = buttons & ~previous;
    const bool toggle = (buttons & chord) == chord && (previous & chord) != chord;
    previous = buttons;
    if (toggle || (open && (pressed & ORBIS_PAD_BUTTON_CIRCLE))) {
        open = !open;
        return;
    }
    if (!open) return;
    if (pressed & (ORBIS_PAD_BUTTON_UP | ORBIS_PAD_BUTTON_DOWN)) selected ^= 1;
    if (pressed & ORBIS_PAD_BUTTON_CROSS) {
        if (selected == 0) no_damage = !no_damage;
        // This byte belongs to the level overlay. Check its collision routine
        // before changing the counter in the active run.
        else if (rd32(nullptr, 0x800e4078) == 0x9182000b && psx_ram[lives] < 9)
            ++psx_ram[lives];
    }
}

void draw_menu(uint32_t* pixels, int width, int height, int stride) {
    const int scale = std::max(1, std::min(width / 260, height / 160));
    const int ox = (width - 220 * scale) / 2, oy = (height - 100 * scale) / 2;
    auto rect = [&](int x, int y, int w, int h, uint32_t color) {
        int left = std::clamp(ox+x*scale, 0, width);
        int right = std::clamp(ox+(x+w)*scale, 0, width);
        int bottom = std::min(height, oy+(y+h)*scale);
        for (int row = std::max(0, oy+y*scale); row < bottom; ++row)
            std::fill(pixels+row*stride+left, pixels+row*stride+right, color);
    };
    auto text = [&](int x, int y, const char* label) {
        struct Vertex { float x, y, z; unsigned color; };
        Vertex quads[1024];
        int count = stb_easy_font_print(0, 0, const_cast<char*>(label), nullptr, quads, sizeof(quads));
        for (int i = 0; i < count; ++i) {
            const Vertex* v = &quads[4*i];
            rect(x+int(v[0].x), y+int(v[0].y), int(v[2].x-v[0].x), int(v[2].y-v[0].y), 0xfff1f6ff);
        }
    };
    rect(0, 0, 220, 100, 0xff34251e);
    rect(0, 0, 220, 2, 0xff54c7ff);
    text(10, 9, "LITTLE RALPH  /  CHEATS");
    rect(5, 29 + selected*21, 210, 18, 0xff735437);
    text(12, 34, "No damage");
    text(171, 34, no_damage ? "ON" : "OFF");
    text(12, 55, "More life  +1");
    char count[16];
    if (rd32(nullptr, 0x800e4078) == 0x9182000b)
        snprintf(count, sizeof(count), "%u / 9", unsigned(psx_ram[lives]));
    else snprintf(count, sizeof(count), "In level");
    text(167, 55, count);
    text(10, 82, "Up/Down   X Select   O Back");
}
}
