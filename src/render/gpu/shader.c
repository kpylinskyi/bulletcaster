#include "render/gpu/shader.h"

#include <SDL3/SDL.h>

#include "core/path.h"

// the stage decides, the suffix only double-checks it: SDL_GPU_SHADERSTAGE_VERTEX is 0,
// so a forgotten .stage would otherwise quietly turn a fragment shader into a vertex one
static bool shader_stage_matches_name(const GpuShaderDesc * desc) {
    const bool named_vertex = SDL_strstr(desc->name, ".vert") != NULL;
    const bool named_fragment = SDL_strstr(desc->name, ".frag") != NULL;

    switch (desc->stage) {
        case SDL_GPU_SHADERSTAGE_VERTEX:   return named_vertex;
        case SDL_GPU_SHADERSTAGE_FRAGMENT: return named_fragment;
        default:                           return false;
    }
}

SDL_GPUShader *shader_load(const GpuDevice * gpu, const GpuShaderDesc * desc) {
    SDL_GPUDevice *device = gpu_device_handle(gpu);
    if (!device || !desc || !desc->name) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot load a shader without a GPU device and a descriptor");
        return NULL;
    }

    if (!shader_stage_matches_name(desc)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Shader '%s' has the wrong stage %d", desc->name, (int) desc->stage);
        return NULL;
    }

    char path[PATH_MAX_LENGTH];
    const int path_length = SDL_snprintf(path, sizeof(path), "%s/%s.%s",
        gpu_device_shader_dir(gpu), desc->name, gpu_device_shader_extension(gpu));
    if (path_length < 0 || (size_t) path_length >= sizeof(path)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Shader path for '%s' is too long", desc->name);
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
        .stage = desc->stage,
        .num_samplers = desc->samplers,
        .num_storage_textures = desc->storage_textures,
        .num_storage_buffers = desc->storage_buffers,
        .num_uniform_buffers = desc->uniform_buffers
    });

    SDL_free(code);

    if (!shader) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create shader '%s': %s", path, SDL_GetError());
    }

    return shader;
}
