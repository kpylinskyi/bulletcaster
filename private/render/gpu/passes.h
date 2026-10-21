//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_PASSES_H
#define BULLETCASTER_PASSES_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"
#include "render/gpu/shader.h"

bool passes_init(GpuDevice * gpu, SDL_GPUTextureFormat depth_format);
void passes_teardown(void);

SDL_GPUGraphicsPipeline *passes_create_graphics_pipeline(
    SDL_GPUDevice *device,
    const char *vertex_name, ShaderResources vertex_resources,
    const char *fragment_name, ShaderResources fragment_resources,
    SDL_GPUCompareOp depth_compare,
    SDL_GPUTextureFormat depth_format
);

#endif //BULLETCASTER_PASSES_H
