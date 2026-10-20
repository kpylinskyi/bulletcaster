#include "render/gpu/shader_internal.h"

#include <SDL3/SDL.h>

SDL_GPUShader *shader_internal_load(SDL_GPUDevice *device, const char * const name, const ShaderResources resources) {
    SDL_GPUShaderStage stage;
    if (SDL_strstr(name, ".vert")) {
        stage = SDL_GPU_SHADERSTAGE_VERTEX;
    } else if (SDL_strstr(name, ".frag")) {
        stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    } else {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Unknown shader stage for '%s'", name);
        return NULL;
    }

#ifdef GAME_SHADER_FORMAT_MSL
    const char * const shader_extension = "msl";
    const char * const entrypoint = "main0";
    const SDL_GPUShaderFormat shader_format = SDL_GPU_SHADERFORMAT_MSL;
#else
    const char * const shader_extension = "spv";
    const char * const entrypoint = "main";
    const SDL_GPUShaderFormat shader_format = SDL_GPU_SHADERFORMAT_SPIRV;
#endif

    char path[256];
    SDL_snprintf(path, sizeof(path), "shaders/%s.%s", name, shader_extension);

    size_t code_size = 0;
    void *code = SDL_LoadFile(path, &code_size);
    if (!code) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to load shader '%s': %s", path, SDL_GetError());
        return NULL;
    }

    SDL_GPUShader *shader = SDL_CreateGPUShader(device, &(SDL_GPUShaderCreateInfo) {
        .code_size = code_size,
        .code = code,
        .entrypoint = entrypoint,
        .format = shader_format,
        .stage = stage,
        .num_samplers = resources.samplers,
        .num_storage_buffers = resources.storage_buffers,
        .num_uniform_buffers = resources.uniform_buffers
    });

    SDL_free(code);

    if (!shader) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create shader '%s': %s", path, SDL_GetError());
    }

    return shader;
}
