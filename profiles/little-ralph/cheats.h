#pragma once
#include <cstdint>

namespace ralph {
extern bool no_damage;
bool menu_open();
void menu_input(uint32_t buttons);
void draw_menu(uint32_t* pixels, int width, int height, int stride);
}
