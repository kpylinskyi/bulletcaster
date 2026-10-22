#include "render/gpu/shader.h"

#include <SDL3/SDL.h>

SDL_GPUShader *shader_load(const GpuDevice * gpu, const char * const name, const ShaderResources resources) {
    SDL_GPUDevice *device = gpu_device_handle(gpu);
    if (!device || !name) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot load a shader without a GPU device and a name");
        return NULL;
    }

    SDL_GPUShaderStage stage;
    if (SDL_strstr(name, ".vert")) {
        stage = SDL_GPU_SHADERSTAGE_VERTEX;
    } else if (SDL_strstr(name, ".frag")) {
        stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    } else {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Unknown shader stage for '%s'", name);
        return NULL;
    }

    char path[256];
    const int path_length = SDL_snprintf(path, sizeof(path), "%s/%s.%s",
        gpu_device_shader_dir(gpu), name, gpu_device_shader_extension(gpu));
    if (path_length < 0 || (size_t) path_length >= sizeof(path)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Shader path for '%s' is too long", name);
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
        .entrypoint = gpu_device_shader_entrypoint(gpu),
        .format = gpu_device_shader_format(gpu),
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
