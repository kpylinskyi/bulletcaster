//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_PASSES_H
#define BULLETCASTER_PASSES_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"
#include "render/gpu/shader.h"

// scene_width: one wall ray is cast per column of the scene
bool passes_init(GpuDevice * gpu, int scene_width);
void passes_teardown(void);

SDL_GPUGraphicsPipeline *passes_create_graphics_pipeline(
    const GpuDevice * gpu,
    const char *vertex_name, ShaderResources vertex_resources,
    const char *fragment_name, ShaderResources fragment_resources,
    SDL_GPUTextureFormat color_format,
    SDL_GPUCompareOp depth_compare,
    SDL_GPUTextureFormat depth_format // SDL_GPU_TEXTUREFORMAT_INVALID for a pass without depth
);

#endif //BULLETCASTER_PASSES_H
