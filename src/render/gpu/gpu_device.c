//
// Created by Kyrylo Pylinskyi on 21/10/2026.
//

#include "render/gpu/gpu_device.h"

#include <SDL3/SDL.h>

#include "core/path.h"

#ifdef NDEBUG
static const bool gpu_debug_default = false;
#else
static const bool gpu_debug_default = true;
#endif

// relative to the executable's folder
static const char * const gpu_shader_dir_default = "shaders";

typedef struct GpuShaderTarget {
    SDL_GPUShaderFormat format;
    const char * extension;
    const char * entrypoint;
} GpuShaderTarget;

#ifdef GAME_SHADER_FORMAT_MSL
static const GpuShaderTarget gpu_shader_target = {
    .format = SDL_GPU_SHADERFORMAT_MSL,
    .extension = "msl",
    .entrypoint = "main0"
};
#else
static const GpuShaderTarget gpu_shader_target = {
    .format = SDL_GPU_SHADERFORMAT_SPIRV,
    .extension = "spv",
    .entrypoint = "main"
};
#endif

struct GpuDevice {
    SDL_GPUDevice * device;
    GpuShaderTarget shader;
    SDL_GPUTextureFormat depth_format;
    SDL_GPUSampler * samplers[GPU_SAMPLER_COUNT];
    char * shader_dir;
};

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

static SDL_GPUTextureFormat gpu_pick_depth_format(SDL_GPUDevice * device) {
    static const SDL_GPUTextureFormat candidates[] = {
        SDL_GPU_TEXTUREFORMAT_D32_FLOAT,   // all backends
        SDL_GPU_TEXTUREFORMAT_D24_UNORM,   // not on Apple Silicon
        SDL_GPU_TEXTUREFORMAT_D16_UNORM    // universal fallback
    };

    for (size_t i = 0; i < SDL_arraysize(candidates); ++i) {
        if (SDL_GPUTextureSupportsFormat(device, candidates[i], SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET)) {
            return candidates[i];
        }
    }

    return SDL_GPU_TEXTUREFORMAT_INVALID;
}

// one entry per GpuSamplerKind; designated indices keep the table in enum order
static const SDL_GPUSamplerCreateInfo gpu_sampler_infos[GPU_SAMPLER_COUNT] = {
    [GPU_SAMPLER_POINT_CLAMP] = {
        .min_filter = SDL_GPU_FILTER_NEAREST,
        .mag_filter = SDL_GPU_FILTER_NEAREST,
        .mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST,
        .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE
    }
};

static bool gpu_init_samplers(GpuDevice * gpu) {
    for (int kind = 0; kind < GPU_SAMPLER_COUNT; ++kind) {
        gpu->samplers[kind] = SDL_CreateGPUSampler(gpu->device, &gpu_sampler_infos[kind]);
        if (!gpu->samplers[kind]) {
            SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create sampler %d: %s", kind, SDL_GetError());
            return false;
        }
    }
    return true;
}

static void gpu_release_samplers(GpuDevice * gpu) {
    for (int kind = 0; kind < GPU_SAMPLER_COUNT; ++kind) {
        if (gpu->samplers[kind]) {
            SDL_ReleaseGPUSampler(gpu->device, gpu->samplers[kind]);
            gpu->samplers[kind] = NULL;
        }
    }
}

GpuDevice * gpu_device_create(const GpuDeviceDesc * desc) {
    const bool debug = desc ? desc->debug : gpu_debug_default;
    char default_shader_dir[PATH_MAX_LENGTH];
    const char * shader_dir = desc ? desc->shader_dir : NULL;
    if (!shader_dir) {
        if (!path_resolve(default_shader_dir, sizeof(default_shader_dir), gpu_shader_dir_default)) {
            return NULL;
        }
        shader_dir = default_shader_dir;
    }

    GpuDevice * gpu = SDL_calloc(1, sizeof(*gpu));
    if (!gpu) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to allocate GPU device: %s", SDL_GetError());
        return NULL;
    }

    gpu->shader = gpu_shader_target;

    gpu->shader_dir = SDL_strdup(shader_dir);
    if (!gpu->shader_dir) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to copy shader directory: %s", SDL_GetError());
        gpu_device_destroy(gpu);
        return NULL;
    }

    gpu->device = SDL_CreateGPUDevice(gpu->shader.format, debug, NULL);
    if (!gpu->device) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create GPU device: %s", SDL_GetError());
        gpu_device_destroy(gpu);
        return NULL;
    }

    // needs a live device: format support is a per-device query
    gpu->depth_format = gpu_pick_depth_format(gpu->device);
    if (gpu->depth_format == SDL_GPU_TEXTUREFORMAT_INVALID) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU device has no usable depth format");
        gpu_device_destroy(gpu);
        return NULL;
    }

    if (!gpu_init_samplers(gpu)) {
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
        gpu_release_samplers(gpu);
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
    return gpu ? gpu->shader.format : SDL_GPU_SHADERFORMAT_INVALID;
}

SDL_GPUTextureFormat gpu_device_depth_format(const GpuDevice * gpu) {
    return gpu ? gpu->depth_format : SDL_GPU_TEXTUREFORMAT_INVALID;
}

SDL_GPUSampler * gpu_device_sampler(const GpuDevice * gpu, const GpuSamplerKind kind) {
    if (!gpu || (unsigned) kind >= GPU_SAMPLER_COUNT) return NULL;
    return gpu->samplers[kind];
}

const char * gpu_device_shader_extension(const GpuDevice * gpu) {
    return gpu ? gpu->shader.extension : NULL;
}

const char * gpu_device_shader_entrypoint(const GpuDevice * gpu) {
    return gpu ? gpu->shader.entrypoint : NULL;
}

const char * gpu_device_shader_dir(const GpuDevice * gpu) {
    return gpu ? gpu->shader_dir : NULL;
}
