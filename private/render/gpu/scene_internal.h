//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_SCENE_INTERNAL_H
#define BULLETCASTER_SCENE_INTERNAL_H

#include <SDL3/SDL_gpu.h>

SDL_GPUTexture *scene_internal_get_color_texture(void);
SDL_GPUTexture *scene_internal_get_depth_texture(void);
SDL_GPUTextureFormat scene_internal_get_depth_format(void);
SDL_GPUSampler *scene_internal_get_sampler(void);

#endif //BULLETCASTER_SCENE_INTERNAL_H
