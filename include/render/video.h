//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#ifndef BULLETCASTER_VIDEO_H
#define BULLETCASTER_VIDEO_H

#include <stdbool.h>

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_stdinc.h>

bool video_init(void);
void video_teardown(void);

void video_set_mouse_relative_mode(bool enabled);

// wraps a scene-owned GPU texture for presentation ( passing NULL releases the wrapper )
bool video_set_scene_texture(SDL_GPUTexture *texture);

// camera roll and horizontal shear applied to the scene when it is presented
void video_set_view_transform(double roll_angle, double shear_amount);

void video_present(void);

// queues a line of debug text, drawn on top of the frame by the next video_present
void video_debug_text(SDL_PRINTF_FORMAT_STRING const char *fmt, ...) SDL_PRINTF_VARARG_FUNC(1);

int video_get_width(void);
int video_get_height(void);

#endif //BULLETCASTER_VIDEO_H
