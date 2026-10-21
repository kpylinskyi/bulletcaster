#ifndef BULLETCASTER_SHADER_H
#define BULLETCASTER_SHADER_H

#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"

typedef struct {
    Uint32 samplers;
    Uint32 storage_buffers;
    Uint32 uniform_buffers;
} ShaderResources;

// loads <shader_dir>/<name>.<spv|msl> for the device's shader format;
// the stage is taken from the .vert / .frag extension
SDL_GPUShader *shader_load(const GpuDevice *gpu, const char *name, ShaderResources resources);

#endif //BULLETCASTER_SHADER_H
