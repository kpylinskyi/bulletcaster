//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#include "render/framebuffer.h"
#include "render/framebuffer_internal.h"

#include <SDL3/SDL.h>

#include <stdlib.h>
#include <string.h>

static uint32_t *framebuffer = NULL;

bool framebuffer_init(void) {
    if (framebuffer) {
        return true;
    }

    framebuffer = malloc(
        (size_t) FRAMEBUFFER_WIDTH *
        (size_t) FRAMEBUFFER_HEIGHT *
        sizeof(*framebuffer)
    );
    if (!framebuffer) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Failed to allocate framebuffer");
        return false;
    }

    return true;
}

void framebuffer_teardown(void) {
    free(framebuffer);
    framebuffer = NULL;
}

void framebuffer_clear(void) {
    if (!framebuffer) {
        return;
    }

    memset(
        framebuffer,
        0,
        (size_t) FRAMEBUFFER_WIDTH *
        (size_t) FRAMEBUFFER_HEIGHT *
        sizeof(*framebuffer)
    );
}

uint32_t *framebuffer_internal_get_pixels(void) {
    return framebuffer;
}

void framebuffer_set_pixel(const int x, const int y, const uint32_t color) {
    if (!framebuffer || x < 0 || x >= FRAMEBUFFER_WIDTH ||
        y < 0 || y >= FRAMEBUFFER_HEIGHT) {
        return;
    }

    framebuffer[y * FRAMEBUFFER_WIDTH + x] = color;
}

void framebuffer_set_vertical_line(const int x, int y_start, int y_end, const uint32_t color ) {
    if (!framebuffer || x < 0 || x >= FRAMEBUFFER_WIDTH || y_start > y_end ||
        y_start >= FRAMEBUFFER_HEIGHT || y_end < 0) {
        return;
    }

    if (y_start < 0) {
        y_start = 0;
    }
    if (y_end >= FRAMEBUFFER_HEIGHT) {
        y_end = FRAMEBUFFER_HEIGHT - 1;
    }

    for (int y = y_start; y <= y_end; ++y) {
        framebuffer[y * FRAMEBUFFER_WIDTH + x] = color;
    }
}