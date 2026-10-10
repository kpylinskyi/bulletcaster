//
// Created by Kyrylo Pylinskyi on 13/09/2026.
//

#include "core/clock.h"
#include "core/mathutil.h"

#include <SDL3/SDL_timer.h>

static Uint64 frequency = 0;
static Uint64 last_counter = 0;

static const double clock_max_delta = 0.05;

void clock_init(void) {
    frequency = SDL_GetPerformanceFrequency();
    last_counter = SDL_GetPerformanceCounter();
}

double clock_tick(void) {
    const Uint64 now = SDL_GetPerformanceCounter();
    const double delta = (double) (now - last_counter) / (double) frequency;
    last_counter = now;
    return CLAMP(delta, 0, clock_max_delta);
}