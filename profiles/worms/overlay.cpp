#include "psxrt.h"

extern "C" {
extern const PsxFunc front_table[];
extern const unsigned front_count, front_base, front_size, front_hash;
void rt_register_table(const PsxFunc*, unsigned);
void rt_unregister_table(const PsxFunc*, unsigned);

static bool active;
void worms_overlay_unload() {
    if (active) rt_unregister_table(front_table, front_count);
    active = false;
}

void worms_overlay_loaded() {
    // Only activate at a completed overlay transfer, before game code changes its data.
    auto* data = psx_ram + (front_base & (PSX_RAM_SIZE - 1));
    uint32_t hash = 2166136261u;
    for (unsigned i = 0; i < front_size; ++i) hash = (hash ^ data[i]) * 16777619u;
    if (hash == front_hash) {
        rt_register_table(front_table, front_count);
        active = true;
        fprintf(stderr, "FRONT.BIN: %u static functions active\n", front_count);
    } else {
        fprintf(stderr, "Overlay loaded: module %u, interpreted\n", rd32(nullptr, 0x80011de8));
    }
}
}
