//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#define GAME_WIDTH 1920
#define GAME_HEIGHT 1280

#include "video.h"

#include <SDL3/SDL.h>

#include <stdlib.h>
#include <string.h>
#include <math.h>

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;
static uint32_t *framebuffer = NULL;
static uint32_t *scratch_row = NULL;
static uint32_t *scratch_framebuffer = NULL;

bool video_init(void) {
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        SDL_LogError(
            SDL_LOG_CATEGORY_VIDEO,
            "Failed to initialize video subsystem: %s",
            SDL_GetError()
        );

        return false;
    }

    window = SDL_CreateWindow("Bullet Caster", GAME_WIDTH, GAME_HEIGHT, SDL_WINDOW_RESIZABLE);
    if (!window) {
        SDL_LogError(
            SDL_LOG_CATEGORY_VIDEO,
            "Failed to create window: %s",
            SDL_GetError()
        );

        goto fail;
    }

    renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        SDL_LogError(
            SDL_LOG_CATEGORY_RENDER,
            "Failed to create renderer: %s",
            SDL_GetError()
        );

        goto fail;
    }

    SDL_SetRenderLogicalPresentation(renderer, GAME_WIDTH, GAME_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    framebuffer = (uint32_t*)malloc(GAME_WIDTH * GAME_HEIGHT * sizeof(uint32_t));
    if (!framebuffer) {
        SDL_LogError(
            SDL_LOG_CATEGORY_APPLICATION,
            "Failed to allocate framebuffer"
        );

        goto fail;
    }

    scratch_row = (uint32_t*)malloc(GAME_WIDTH * sizeof(uint32_t));
    if (!scratch_row) {
        SDL_LogError(
            SDL_LOG_CATEGORY_APPLICATION,
            "Failed to allocate scratch row"
        );

        goto fail;
    }

    scratch_framebuffer = (uint32_t*)malloc(GAME_WIDTH * GAME_HEIGHT * sizeof(uint32_t));
    if (!scratch_framebuffer) {
        SDL_LogError(
            SDL_LOG_CATEGORY_APPLICATION,
            "Failed to allocate scratch framebuffer"
        );

        goto fail;
    }

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, GAME_WIDTH, GAME_HEIGHT);
    if (!texture) {
        SDL_LogError(
            SDL_LOG_CATEGORY_RENDER,
            "Failed to create texture: %s",
            SDL_GetError()
        );

        goto fail;
    }

    return true;

fail:
    video_teardown();

    return false;
}

void video_set_mouse_relative_mode(const bool enabled) {
    SDL_SetWindowRelativeMouseMode(window, enabled);
}

void video_clear(void) {
    memset(framebuffer, 0, GAME_WIDTH * GAME_HEIGHT * sizeof(uint32_t));
}

void video_draw_point(int x_pos, int y_pos, uint32_t color) {
    if (x_pos < 0 || x_pos >= GAME_WIDTH || y_pos < 0 || y_pos >= GAME_HEIGHT) {
        return;
    }

    framebuffer[y_pos * GAME_WIDTH + x_pos] = color;
}

void video_draw_vline(int x_pos, int y_start, int y_end, uint32_t color) {
    if (x_pos < 0 || x_pos >= GAME_WIDTH) return;
    if (y_start > y_end) return;

    if (y_start < 0) y_start = 0;
    if (y_end >= GAME_HEIGHT) y_end = GAME_HEIGHT - 1;

    for (int y = y_start; y <= y_end; ++y) {
        framebuffer[y * GAME_WIDTH + x_pos] = color;
    }
}

void video_draw_rect(int x_pos, int y_pos, int width, int height, uint32_t color) {
    if (width <= 0 || height <= 0) return;

    for (int x = x_pos; x < x_pos + width; ++x) {
        video_draw_vline(x, y_pos, y_pos + height - 1, color);
    }
}


void video_present(void) {
    SDL_UpdateTexture(texture, NULL, framebuffer, GAME_WIDTH * (int)sizeof(uint32_t));

    SDL_SetRenderDrawColor(renderer, 111, 111, 111, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);

    SDL_RenderPresent(renderer);
}

void video_apply_shear(const double shear_amount) {
    if (!isfinite(shear_amount) || shear_amount == 0.0) return;

    const double center_y = GAME_HEIGHT / 2.0;
    for (int y = 0; y < GAME_HEIGHT; ++y) {
        const int shift = (int)lround(shear_amount * (y - center_y));
        if (shift == 0) continue;

        memcpy(scratch_row, &framebuffer[y * GAME_WIDTH], GAME_WIDTH * sizeof(uint32_t));

        for (int x = 0; x < GAME_WIDTH; ++x) {
            const int src_x = x - shift;
            framebuffer[y * GAME_WIDTH + x] =
                (src_x < 0 || src_x >= GAME_WIDTH) 
                    ? 0x000000FF 
                    : scratch_row[src_x];
        }
    }
}

void video_apply_roll(const double roll_angle) {
    if (!isfinite(roll_angle) || roll_angle == 0.0) return;

    const double cosine = cos(roll_angle);
    const double sine = sin(roll_angle);
    const double center_x = GAME_WIDTH / 2.0;
    const double center_y = GAME_HEIGHT / 2.0;

    memcpy(
        scratch_framebuffer,
        framebuffer,
        GAME_WIDTH * GAME_HEIGHT * sizeof(uint32_t)
    );

    for (int y = 0; y < GAME_HEIGHT; ++y) {
        for (int x = 0; x < GAME_WIDTH; ++x) {
            const double offset_x = x - center_x;
            const double offset_y = y - center_y;
            const int source_x = (int)lround(
                center_x + cosine * offset_x + sine * offset_y
            );
            const int source_y = (int)lround(
                center_y - sine * offset_x + cosine * offset_y
            );

            framebuffer[y * GAME_WIDTH + x] =
                source_x < 0 || source_x >= GAME_WIDTH ||
                source_y < 0 || source_y >= GAME_HEIGHT
                    ? 0x000000FF
                    : scratch_framebuffer[source_y * GAME_WIDTH + source_x];
        }
    }
}

void video_teardown(void) {
    if ( texture )
        SDL_DestroyTexture(texture);

    if ( renderer )
        SDL_DestroyRenderer(renderer);

    if ( window )
        SDL_DestroyWindow(window);

    if ( framebuffer )
        free(framebuffer);

    if ( scratch_row )
        free(scratch_row);

    if ( scratch_framebuffer )
        free(scratch_framebuffer);

    SDL_QuitSubSystem(SDL_INIT_VIDEO);

    video_set_mouse_relative_mode(false);

    texture = NULL;
    framebuffer = NULL;
    scratch_row = NULL;
    scratch_framebuffer = NULL;
    renderer = NULL;
    window = NULL;
}

int video_get_width(void) {
    return GAME_WIDTH;
}

int video_get_height(void) {
    return GAME_HEIGHT;
}