//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_WORLD_PASS_H
#define BULLETCASTER_WORLD_PASS_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"

bool world_pass_init(GpuDevice *gpu, SDL_GPUTextureFormat depth_format);
void world_pass_teardown(GpuDevice *gpu);
void world_pass_record(SDL_GPURenderPass *pass);

#endif //BULLETCASTER_WORLD_PASS_H
