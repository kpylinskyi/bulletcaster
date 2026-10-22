#include "render/shader.h"

#include <SDL3/SDL.h>

#include "core/path.h"

#ifdef GAME_SHADER_FORMAT_MSL
// Metal reserves "main", shadercross renames the entry point
#define SHADER_EXTENSION "msl"
#define SHADER_ENTRYPOINT "main0"
#else
#define SHADER_EXTENSION "spv"
#define SHADER_ENTRYPOINT "main"
#endif

SDL_GPUShader *shader_load(SDL_GPUDevice *device, const char * const name, const ShaderResources resources) {
    SDL_GPUShaderStage stage;
    if (SDL_strstr(name, ".vert")) {
        stage = SDL_GPU_SHADERSTAGE_VERTEX;
    } else if (SDL_strstr(name, ".frag")) {
        stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    } else {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Unknown shader stage for '%s'", name);
        return NULL;
    }

    char relative[256];
    SDL_snprintf(relative, sizeof(relative), "shaders/%s." SHADER_EXTENSION, name);

    char path[PATH_MAX_LENGTH];
    if (!path_resolve(path, sizeof(path), relative)) {
        return NULL;
    }

    size_t code_size = 0;
    void *code = SDL_LoadFile(path, &code_size);
    if (!code) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to load shader '%s': %s", path, SDL_GetError());
        return NULL;
    }

    SDL_GPUShader *shader = SDL_CreateGPUShader(device, &(SDL_GPUShaderCreateInfo) {
        .code_size = code_size,
        .code = code,
        .entrypoint = SHADER_ENTRYPOINT,
        .format = SHADER_FORMAT,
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
