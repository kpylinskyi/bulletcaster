#include "render/gpu/scene.h"
#include "render/gpu/scene_internal.h"

#include <SDL3/SDL.h>

static SDL_GPUDevice *device = NULL;
static SDL_GPUTexture *color_texture = NULL;
static SDL_GPUTexture *depth_texture = NULL;
static SDL_GPUTextureFormat depth_format = SDL_GPU_TEXTUREFORMAT_INVALID;

bool scene_init(SDL_GPUDevice *gpu_device, const int width, const int height) {
    if (!gpu_device || width <= 0 || height <= 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot initialize scene targets with invalid device or dimensions");
        return false;
    }

    if (device || color_texture || depth_texture) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Scene targets are already initialized");
        return false;
    }

    device = gpu_device;
    color_texture = SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo) {
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = SCENE_COLOR_FORMAT,
        .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = (Uint32) width,
        .height = (Uint32) height,
        .layer_count_or_depth = 1,
        .num_levels = 1
    });
    if (!color_texture) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create scene color target: %s", SDL_GetError());
        scene_teardown();
        return false;
    }

    depth_format = SDL_GPUTextureSupportsFormat(
        device,
        SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        SDL_GPU_TEXTURETYPE_2D,
        SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET
    ) ? SDL_GPU_TEXTUREFORMAT_D32_FLOAT : SDL_GPU_TEXTUREFORMAT_D16_UNORM;

    depth_texture = SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo) {
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = depth_format,
        .usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
        .width = (Uint32) width,
        .height = (Uint32) height,
        .layer_count_or_depth = 1,
        .num_levels = 1
    });
    if (!depth_texture) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create scene depth target: %s", SDL_GetError());
        scene_teardown();
        return false;
    }

    return true;
}

void scene_teardown(void) {
    if (device) {
        if (color_texture) SDL_ReleaseGPUTexture(device, color_texture);
        if (depth_texture) SDL_ReleaseGPUTexture(device, depth_texture);
    }

    color_texture = NULL;
    depth_texture = NULL;
    device = NULL;
    depth_format = SDL_GPU_TEXTUREFORMAT_INVALID;
}

void scene_render(const FrameView *view) {
    (void) view;
}

SDL_GPUTexture *scene_internal_get_color_texture(void) {
    return color_texture;
}

SDL_GPUTexture *scene_internal_get_depth_texture(void) {
    return depth_texture;
}

SDL_GPUTextureFormat scene_internal_get_depth_format(void) {
    return depth_format;
}