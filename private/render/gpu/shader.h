#ifndef BULLETCASTER_SHADER_H
#define BULLETCASTER_SHADER_H

#include <SDL3/SDL_gpu.h>

typedef struct {
    Uint32 samplers;
    Uint32 storage_buffers;
    Uint32 uniform_buffers;
} ShaderResources;

// loads shaders/<name>.spv; the stage is taken from the .vert / .frag extension
SDL_GPUShader *shader_internal_load(SDL_GPUDevice *device, const char *name, ShaderResources resources);

#endif //BULLETCASTER_SHADER_H
