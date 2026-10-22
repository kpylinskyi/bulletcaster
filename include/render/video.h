//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#ifndef BULLETCASTER_VIDEO_H
#define BULLETCASTER_VIDEO_H

#include <stdbool.h>

#include <SDL3/SDL_gpu.h>

// force_cpu skips the GPU and uses the CPU renderer, which is also the fallback
// when no GPU device can be created
bool video_init(bool force_cpu);
void video_teardown(void);

void video_set_mouse_relative_mode(bool enabled);

// GPU renderer: wraps the scene-owned GPU texture
bool video_set_scene_texture(SDL_GPUTexture *texture, int width, int height);
// CPU renderer: a streaming RGBA32 texture, filled with SDL_UpdateTexture
bool video_create_scene_texture(int width, int height);
void video_destroy_scene_texture(void);

int video_get_width(void);
int video_get_height(void);

#endif //BULLETCASTER_VIDEO_H
