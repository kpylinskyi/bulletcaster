#ifndef BULLETCASTER_SHADER_H
#define BULLETCASTER_SHADER_H

#include <SDL3/SDL_gpu.h>

// picked at build time by GAME_SHADER_FORMAT in cmake/Shaders.cmake
#ifdef GAME_SHADER_FORMAT_MSL
#define SHADER_FORMAT SDL_GPU_SHADERFORMAT_MSL
#else
#define SHADER_FORMAT SDL_GPU_SHADERFORMAT_SPIRV
#endif

typedef struct {
    Uint32 samplers;
    Uint32 storage_buffers;
    Uint32 uniform_buffers;
} ShaderResources;

// loads shaders/<name>.spv (or .msl); the stage is taken from the .vert / .frag extension
SDL_GPUShader *shader_load(SDL_GPUDevice *device, const char *name, ShaderResources resources);

#endif //BULLETCASTER_SHADER_H
