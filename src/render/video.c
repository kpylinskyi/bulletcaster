//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#include "render/video.h"
#include "render/framebuffer.h"
#include "render/framebuffer_internal.h"

#include <SDL3/SDL.h>

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;

bool video_init(void) {
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        SDL_LogError(
            SDL_LOG_CATEGORY_VIDEO,
            "Failed to initialize video subsystem: %s",
            SDL_GetError()
        );

        return false;
    }

    window = SDL_CreateWindow(
        "Bullet Caster",
        FRAMEBUFFER_WIDTH,
        FRAMEBUFFER_HEIGHT,
        SDL_WINDOW_RESIZABLE
    );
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

    SDL_SetRenderLogicalPresentation(
        renderer,
        FRAMEBUFFER_WIDTH,
        FRAMEBUFFER_HEIGHT,
        SDL_LOGICAL_PRESENTATION_LETTERBOX
    );

    if (!framebuffer_init()) {
        goto fail;
    }

    texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_STREAMING,
        FRAMEBUFFER_WIDTH,
        FRAMEBUFFER_HEIGHT
    );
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
    if (window) {
        SDL_SetWindowRelativeMouseMode(window, enabled);
    }
}

void video_clear(void) {
    framebuffer_clear();
}

void video_draw_point(const int x_pos, const int y_pos, const uint32_t color) {
    framebuffer_set_pixel(x_pos, y_pos, color);
}

void video_draw_vline(const int x_pos, const int y_start, const int y_end, const uint32_t color) {
    framebuffer_set_vertical_line(x_pos, y_start, y_end, color);
}

void video_draw_rect(const int x_pos, const int y_pos, const int width, const int height, const uint32_t color) {
    if (width <= 0 || height <= 0) return;

    for (int x = x_pos; x < x_pos + width; ++x) {
        video_draw_vline(x, y_pos, y_pos + height - 1, color);
    }
}


void video_present(void) {
    uint32_t *pixels = framebuffer_internal_get_pixels();
    if (!texture || !renderer || !pixels) return;

    SDL_UpdateTexture(
        texture,
        NULL,
        pixels,
        FRAMEBUFFER_WIDTH * (int)sizeof(*pixels)
    );

    SDL_SetRenderDrawColor(renderer, 111, 111, 111, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);

    SDL_RenderPresent(renderer);
}

void video_teardown(void) {
    video_set_mouse_relative_mode(false);

    if ( texture )
        SDL_DestroyTexture(texture);

    if ( renderer )
        SDL_DestroyRenderer(renderer);

    if ( window )
        SDL_DestroyWindow(window);

    framebuffer_teardown();

    SDL_QuitSubSystem(SDL_INIT_VIDEO);

    texture = NULL;
    renderer = NULL;
    window = NULL;
}

int video_get_width(void) {
    return FRAMEBUFFER_WIDTH;
}

int video_get_height(void) {
    return FRAMEBUFFER_HEIGHT;
}