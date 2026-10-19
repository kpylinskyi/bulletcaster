//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#ifndef BULLETCASTER_VIDEO_H
#define BULLETCASTER_VIDEO_H

#include <stdbool.h>
#include <stdint.h>

#include <SDL3/SDL_stdinc.h>

bool video_init(void);
void video_teardown(void);

void video_set_mouse_relative_mode(bool enabled);

void video_clear(void);
void video_present(void);

void video_draw_point(int x_pos, int y_pos, uint32_t color);
void video_draw_vline(int x_pos, int y_start, int y_end, uint32_t color);
void video_draw_rect(int x_pos, int y_pos, int width, int height, uint32_t color);

// queues a line of debug text, drawn on top of the frame by the next video_present
void video_debug_text(SDL_PRINTF_FORMAT_STRING const char *fmt, ...) SDL_PRINTF_VARARG_FUNC(1);

int video_get_width(void);
int video_get_height(void);

#endif //BULLETCASTER_VIDEO_H
