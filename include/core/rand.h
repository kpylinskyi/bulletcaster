//
// Created by Kyrylo Pylinskyi on 29/09/2026.
//

#ifndef BULLETCASTER_RAND_H
#define BULLETCASTER_RAND_H

#include <stdint.h>

void rand_seed(void);
uint32_t rand_next_u32(void);
double rand_unit_d(void);

int rand_range_i(int min, int max);
float rand_range_f(float min, float max);
double rand_range_d(double min, double max);

#define RAND_RANGE(min, max) \
    _Generic((min),           \
        int: rand_range_i,     \
        float: rand_range_f,    \
        double: rand_range_d     \
    )((min), (max))

#endif //BULLETCASTER_RAND_H
