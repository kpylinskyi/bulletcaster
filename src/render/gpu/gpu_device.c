//
// Created by Kyrylo Pylinskyi on 21/10/2026.
//

#include "render/gpu/gpu_device.h"

#include <SDL3/SDL.h>

#ifdef NDEBUG
static const bool gpu_debug_default = false;
#else
static const bool gpu_debug_default = true;
#endif

static const char * const gpu_shader_dir_default = "shaders";

struct GpuDevice {
    SDL_GPUDevice * device;
    SDL_GPUShaderFormat shader_format;
    char * shader_dir;
};

static SDL_GPUShaderFormat gpu_pick_shader_format(void) {
#ifdef GAME_SHADER_FORMAT_MSL
    return SDL_GPU_SHADERFORMAT_MSL;
#else
    return SDL_GPU_SHADERFORMAT_SPIRV;
#endif
}

static void gpu_log_device_info(SDL_GPUDevice * device) {
    const SDL_PropertiesID props = SDL_GetGPUDeviceProperties(device);
    const char * name = SDL_GetStringProperty(props, SDL_PROP_GPU_DEVICE_NAME_STRING, "unknown");
    const char * driver = SDL_GetGPUDeviceDriver(device);
    const char * driver_info = SDL_GetStringProperty(props, SDL_PROP_GPU_DEVICE_DRIVER_INFO_STRING, NULL);

    if (driver_info && driver_info[0] != '\0') {
        SDL_Log("GPU: %s (%s, %s)", name, driver, driver_info);
    } else {
        SDL_Log("GPU: %s (%s)", name, driver);
    }
}

GpuDevice * gpu_device_create(const GpuDeviceDesc * desc) {
    const bool debug = desc ? desc->debug : gpu_debug_default;
    const char * shader_dir = desc && desc->shader_dir ? desc->shader_dir : gpu_shader_dir_default;

    GpuDevice * gpu = SDL_calloc(1, sizeof(*gpu));
    if (!gpu) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to allocate GPU device: %s", SDL_GetError());
        return NULL;
    }

    gpu->shader_format = gpu_pick_shader_format();

    gpu->shader_dir = SDL_strdup(shader_dir);
    if (!gpu->shader_dir) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to copy shader directory: %s", SDL_GetError());
        gpu_device_destroy(gpu);
        return NULL;
    }

    gpu->device = SDL_CreateGPUDevice(gpu->shader_format, debug, NULL);
    if (!gpu->device) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create GPU device: %s", SDL_GetError());
        gpu_device_destroy(gpu);
        return NULL;
    }

    gpu_log_device_info(gpu->device);
    return gpu;
}

void gpu_device_destroy(GpuDevice * gpu) {
    if (!gpu) return;

    if (gpu->device) {
        SDL_WaitForGPUIdle(gpu->device);
        SDL_DestroyGPUDevice(gpu->device);
    }

    SDL_free(gpu->shader_dir);
    SDL_free(gpu);
}

void gpu_device_wait_idle(const GpuDevice * gpu) {
    if (gpu && gpu->device) {
        SDL_WaitForGPUIdle(gpu->device);
    }
}

SDL_GPUDevice * gpu_device_handle(const GpuDevice * gpu) {
    return gpu ? gpu->device : NULL;
}

SDL_GPUShaderFormat gpu_device_shader_format(const GpuDevice * gpu) {
    return gpu ? gpu->shader_format : SDL_GPU_SHADERFORMAT_INVALID;
}

const char * gpu_device_shader_dir(const GpuDevice * gpu) {
    return gpu ? gpu->shader_dir : NULL;
}
