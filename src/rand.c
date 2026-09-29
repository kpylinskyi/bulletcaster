//
// Created by Kyrylo Pylinskyi on 29/09/2026.
//

#include "rand.h"

#include <SDL3/SDL.h>

void rand_seed(void) {
    SDL_srand(SDL_GetPerformanceCounter());
}

uint32_t rand_next_u32(void) {
    return SDL_rand_bits();
}

double rand_unit_d(void) {
    const uint64_t high_bits = (uint64_t)(SDL_rand_bits() >> 5);
    const uint64_t low_bits = (uint64_t)(SDL_rand_bits() >> 6);
    return (double)((high_bits << 26) | low_bits) * (1.0 / 9007199254740992.0);
}

float rand_range_f(const float min, const float max) {
    return (float) rand_range_d((double) min, (double) max);
}

double rand_range_d(double min, double max) {
    if (min > max) {
        const double temp = min;
        min = max;
        max = temp;
    }

    const double fraction = rand_unit_d();
    return (1.0 - fraction) * min + fraction * max;
}