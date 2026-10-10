//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#define GAME_WIDTH 1920
#define GAME_HEIGHT 1280

#include "render/video.h"

#include <SDL3/SDL.h>

#include <stdlib.h>
#include <string.h>

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;
static uint32_t *framebuffer = NULL;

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

uint32_t *video_get_framebuffer(void) {
    return framebuffer;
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

    SDL_QuitSubSystem(SDL_INIT_VIDEO);

    video_set_mouse_relative_mode(false);

    texture = NULL;
    framebuffer = NULL;
    renderer = NULL;
    window = NULL;
}

int video_get_width(void) {
    return GAME_WIDTH;
}

int video_get_height(void) {
    return GAME_HEIGHT;
}