#ifndef BULLETCASTER_PIPELINE_INTERNAL_H
#define BULLETCASTER_PIPELINE_INTERNAL_H

#include <SDL3/SDL_gpu.h>

#include "render/gpu/shader_internal.h"

SDL_GPUGraphicsPipeline *pipeline_internal_create(
    SDL_GPUDevice *device,
    const char *vertex_name, ShaderResources vertex_resources,
    const char *fragment_name, ShaderResources fragment_resources,
    SDL_GPUCompareOp depth_compare,
    SDL_GPUTextureFormat depth_format
);

#endif //BULLETCASTER_PIPELINE_INTERNAL_H
