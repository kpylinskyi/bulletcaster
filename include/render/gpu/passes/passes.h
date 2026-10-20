//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_PASSES_H
#define BULLETCASTER_PASSES_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

bool passes_init(SDL_GPUDevice *device, SDL_GPUTextureFormat depth_format);
void passes_teardown(void);

#endif //BULLETCASTER_PASSES_H
