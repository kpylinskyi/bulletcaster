//
// Created by Kyrylo Pylinskyi on 29/09/2026.
//

#ifndef BULLETCASTER_MATHUTIL_H
#define BULLETCASTER_MATHUTIL_H

typedef struct {
    double x;
    double y;
} Vector2;

#define TAU 6.283185307179586

#define COUNT_OF(array) ((int) (sizeof(array) / sizeof((array)[0])))

static inline int clamp_i(const int val, const int min, const int max) {
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

static inline float clamp_f(const float val, const float min, const float max) {
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

static inline double clamp_d(const double val, const double min, const double max) {
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

#define CLAMP(value, min, max) \
    _Generic((value), \
        int: clamp_i,  \
        float: clamp_f, \
        double: clamp_d  \
    )((value), (min), (max))

#endif //BULLETCASTER_MATHUTIL_H
