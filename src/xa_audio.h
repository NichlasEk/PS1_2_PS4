#pragma once
#include <cstdint>

void xa_reset();
void xa_sector(const uint8_t* sector);
void xa_sample(int& left, int& right);
void xa_volume(unsigned index, unsigned reg, uint8_t value);
void xa_mute(bool muted);
