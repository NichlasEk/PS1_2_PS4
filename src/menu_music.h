#pragma once
#include <cstdint>
#include <cstdio>
#include "xa_decode.h"

void menu_music_init(FILE* log, const char* path);
void menu_music_stop();
bool menu_music_sector(uint32_t lba, const uint8_t* sector);
void menu_music_matrix(const int* volume, bool mute);
void menu_music_gain(int left, int right);
unsigned menu_music_mix(XaFrame* stereo, unsigned frames);
