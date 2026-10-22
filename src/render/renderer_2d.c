//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#include "render/renderer_2d.h"

#include <SDL3/SDL.h>

enum {
    DEBUG_TEXT_MAX_LINES = 16,
    DEBUG_TEXT_MAX_CHARS = 64
};

static const float debug_text_scale = 3.0f;
static const float debug_text_padding = 4.0f;

static char debug_text_lines[DEBUG_TEXT_MAX_LINES][DEBUG_TEXT_MAX_CHARS];
static int debug_text_line_count = 0;

bool renderer_2d_init(void) {
    debug_text_line_count = 0;
    return true;
}

void renderer_2d_teardown(void) {
    debug_text_line_count = 0;
}

void renderer_2d_debug_text(const char *fmt, ...) {
    if (debug_text_line_count >= DEBUG_TEXT_MAX_LINES) return;

    va_list args;
    va_start(args, fmt);
    SDL_vsnprintf(debug_text_lines[debug_text_line_count], DEBUG_TEXT_MAX_CHARS, fmt, args);
    va_end(args);

    debug_text_line_count++;
}

static void renderer_2d_draw_debug_text(SDL_Renderer *renderer) {
    if (debug_text_line_count == 0) return;

    const float line_height = (float) SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + 2.0f;
    size_t longest = 0;
    for (int i = 0; i < debug_text_line_count; ++i) {
        const size_t len = SDL_strlen(debug_text_lines[i]);
        if (len > longest) longest = len;
    }

    SDL_SetRenderScale(renderer, debug_text_scale, debug_text_scale);

    const SDL_FRect background = {
        .x = 0.0f,
        .y = 0.0f,
        .w = (float) longest * (float) SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + debug_text_padding * 2.0f,
        .h = (float) debug_text_line_count * line_height + debug_text_padding * 2.0f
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

void renderer_2d_draw(SDL_Renderer *renderer) {
    if (!renderer) {
        debug_text_line_count = 0;
        return;
    }
    renderer_2d_draw_debug_text(renderer);
}
