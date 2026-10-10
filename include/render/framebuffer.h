//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#ifndef BULLETCASTER_FRAMEBUFFER_H
#define BULLETCASTER_FRAMEBUFFER_H

#include <stdbool.h>
#include <stdint.h>

enum {
    FRAMEBUFFER_WIDTH = 1920,
    FRAMEBUFFER_HEIGHT = 1280
};

bool framebuffer_init(void);
void framebuffer_teardown(void);

void framebuffer_clear(void);
void framebuffer_set_pixel(int x, int y, uint32_t color);
void framebuffer_set_vertical_line(int x, int y_start, int y_end, uint32_t color);

#endif //BULLETCASTER_FRAMEBUFFER_H
