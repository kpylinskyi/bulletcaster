//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#ifndef BULLETCASTER_VIDEO_H
#define BULLETCASTER_VIDEO_H

#include <stdbool.h>

#include <SDL3/SDL_gpu.h>

bool video_init(void);
void video_teardown(void);

void video_set_mouse_relative_mode(bool enabled);

// wraps a scene-owned GPU texture for presentation ( passing NULL releases the wrapper )
bool video_set_scene_texture(SDL_GPUTexture *texture);

int video_get_width(void);
int video_get_height(void);

#endif //BULLETCASTER_VIDEO_H
