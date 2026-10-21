//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_SCENE_H
#define BULLETCASTER_SCENE_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"
#include "render/frame_view.h"

#define SCENE_COLOR_FORMAT SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM

bool scene_init(GpuDevice * gpu, int width, int height);
void scene_teardown(void);

bool scene_render(const FrameView *view);

SDL_GPUTexture *scene_get_color_texture(void);
SDL_GPUTextureFormat scene_get_depth_format(void);

#endif //BULLETCASTER_SCENE_H
