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

enum {
    DEBUG_TEXT_MAX_LINES = 16,
    DEBUG_TEXT_MAX_CHARS = 64
};

static const float debug_text_scale = 3.0f;
static const float debug_text_padding = 4.0f;

static char debug_text_lines[DEBUG_TEXT_MAX_LINES][DEBUG_TEXT_MAX_CHARS];
static int debug_text_line_count = 0;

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

void video_debug_text(const char *fmt, ...) {
    if (debug_text_line_count >= DEBUG_TEXT_MAX_LINES) return;

    va_list args;
    va_start(args, fmt);
    SDL_vsnprintf(debug_text_lines[debug_text_line_count], DEBUG_TEXT_MAX_CHARS, fmt, args);
    va_end(args);

    debug_text_line_count++;
}

static void video_render_debug_text(void) {
    if (debug_text_line_count == 0) return;

    const float line_height = (float) SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + 2.0f;

    size_t longest = 0;
    for (int i = 0; i < debug_text_line_count; ++i) {
        const size_t len = SDL_strlen(debug_text_lines[i]);
        if (len > longest) longest = len;
    }

    SDL_SetRenderScale(renderer, debug_text_scale, debug_text_scale);

    const SDL_FRect background = {
        0.0f,
        0.0f,
        (float) longest * (float) SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + debug_text_padding * 2.0f,
        (float) debug_text_line_count * line_height + debug_text_padding * 2.0f
    };
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 160);
    SDL_RenderFillRect(renderer, &background);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    for (int i = 0; i < debug_text_line_count; ++i) {
        SDL_RenderDebugText(
            renderer,
            debug_text_padding,
            debug_text_padding + (float) i * line_height,
            debug_text_lines[i]
        );
    }

    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    debug_text_line_count = 0;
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
    video_render_debug_text();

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