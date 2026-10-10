//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#include "render/video_effects.h"
#include "render/video.h"
#include "render/framebuffer.h"
#include "render/framebuffer_internal.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static uint32_t *scratch_row = NULL;
static uint32_t *scratch_framebuffer = NULL;

bool video_effects_init(void) {
    video_effects_teardown();

    const int width = video_get_width();
    const int height = video_get_height();
    if (!framebuffer_internal_get_pixels() || width <= 0 || height <= 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot initialize video effects without a valid video framebuffer");
        return false;
    }

    scratch_row = malloc((size_t) width * sizeof(*scratch_row));
    if (!scratch_row) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Failed to allocate video effects scratch row");
        return false;
    }

    scratch_framebuffer = malloc((size_t) width * (size_t) height * sizeof(*scratch_framebuffer));
    if (!scratch_framebuffer) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Failed to allocate video effects scratch framebuffer");
        video_effects_teardown();
        return false;
    }

    return true;
}

void video_effects_teardown(void) {
    free(scratch_row);
    free(scratch_framebuffer);
    scratch_row = NULL;
    scratch_framebuffer = NULL;
}

void video_effects_apply_shear(const double shear_amount) {
    if (!isfinite(shear_amount) || shear_amount == 0.0) return;

    uint32_t *pixels = framebuffer_internal_get_pixels();
    if (!pixels || !scratch_row || !scratch_framebuffer) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Video effects are not initialized");
        return;
    }

    const int width = video_get_width();
    const int height = video_get_height();
    const double center_y = height / 2.0;
    for (int y = 0; y < height; ++y) {
        const int shift = (int)lround(shear_amount * (y - center_y));
        if (shift == 0) continue;

        memcpy(scratch_row, &pixels[y * width], (size_t) width * sizeof(*scratch_row));

        for (int x = 0; x < width; ++x) {
            const int src_x = x - shift;
            pixels[y * width + x] =
                (src_x < 0 || src_x >= width)
                    ? 0x000000FF
                    : scratch_row[src_x];
        }
    }
}

void video_effects_apply_roll(const double roll_angle) {
    if (!isfinite(roll_angle) || roll_angle == 0.0) return;

    uint32_t *pixels = framebuffer_internal_get_pixels();
    if (!pixels || !scratch_row || !scratch_framebuffer) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Video effects are not initialized");
        return;
    }

    const int width = video_get_width();
    const int height = video_get_height();
    const double cosine = cos(roll_angle);
    const double sine = sin(roll_angle);
    const double center_x = width / 2.0;
    const double center_y = height / 2.0;

    memcpy(
        scratch_framebuffer,
        pixels,
        (size_t) width * (size_t) height * sizeof(*scratch_framebuffer)
    );

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const double offset_x = x - center_x;
            const double offset_y = y - center_y;
            const int source_x = (int)lround(
                center_x + cosine * offset_x + sine * offset_y
            );
            const int source_y = (int)lround(
                center_y - sine * offset_x + cosine * offset_y
            );

            pixels[y * width + x] =
                source_x < 0 || source_x >= width ||
                source_y < 0 || source_y >= height
                    ? 0x000000FF
                    : scratch_framebuffer[source_y * width + source_x];
        }
    }
}