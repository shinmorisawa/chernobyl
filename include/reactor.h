#pragma once

#include "base.h"

typedef enum ChannelType {
    EMPTY = 0, // empty rods
    FUEL = 1, // actual fuel
    RC_MAN = 2, // manual control rods
    RC_AUTO = 3, // auto rods
    RC_EMER = 4, // az-5 rods, either 0.0 or 1.0
    COOLANT = 5 // coolant (no water)
} ChannelType;

typedef struct Channel {
    f64 flux; // reactivity
    f64 fuel_temp; // fuel temp
    f64 coolant_temp; // coolant temp
    f64 steam_quality; // 0.0 to 1.0 (all water -> all void)
    f64 rod_pos; // 0.0 to 1.0 (fully in -> fully out)
    f64 target_rod_pos;
    f64 xenon; // xenon concentration
    f64 iodine; // same for iodine

    bool is_active; // is a part of the core
    u8 type;
} Channel;

typedef struct Reactor {
    Channel core[32][32];
    f64 total_power;
} Reactor;

void reactor_init(void);
void reactor_tick(f64 dt);
f64 reactor_flux(void);
void reactor_render(void);
