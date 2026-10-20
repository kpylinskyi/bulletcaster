//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_RENDERER_2D_H
#define BULLETCASTER_RENDERER_2D_H

#include <SDL3/SDL_render.h>

bool renderer_2d_init(void);
void renderer_2d_teardown(void);
void renderer_2d_draw(SDL_Renderer *renderer);

// queues text to be drawn by renderer_2d_draw
void renderer_2d_debug_text(SDL_PRINTF_FORMAT_STRING const char *fmt, ...) SDL_PRINTF_VARARG_FUNC(1);

#endif //BULLETCASTER_RENDERER_2D_H
