//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#include "render/video.h"
#include "render/video_internal.h"
#include "render/gpu/gpu_device.h"

#include <SDL3/SDL.h>

enum {
    VIDEO_WIDTH = 1920,
    VIDEO_HEIGHT = 1280
};

static SDL_Window *window = NULL;
static GpuDevice * gpu = NULL;
static SDL_Renderer *renderer = NULL;

// Renderer-side view of the scene-owned GPU texture.
static SDL_Texture *scene_texture = NULL;

bool video_init(void) {
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        SDL_LogError(
            SDL_LOG_CATEGORY_VIDEO,
            "Failed to initialize video subsystem: %s",
            SDL_GetError()
        );

        return false;
    }

    window = SDL_CreateWindow(
        "Bullet Caster",
        VIDEO_WIDTH,
        VIDEO_HEIGHT,
        SDL_WINDOW_RESIZABLE
    );
    if (!window) {
        SDL_LogError(
            SDL_LOG_CATEGORY_VIDEO,
            "Failed to create window: %s",
            SDL_GetError()
        );

        goto fail;
    }

    gpu = gpu_device_create(NULL);
    if (!gpu) goto fail;

    // the 2D renderer shares our device, so it can composite the scene texture
    renderer = SDL_CreateGPURenderer(gpu_device_handle(gpu), window);
    if (!renderer) {
        SDL_LogError(
            SDL_LOG_CATEGORY_RENDER,
            "Failed to create renderer: %s",
            SDL_GetError()
        );

        goto fail;
    }

    SDL_SetRenderVSync(renderer, SDL_RENDERER_VSYNC_DISABLED);

    SDL_SetRenderLogicalPresentation(
        renderer,
        VIDEO_WIDTH,
        VIDEO_HEIGHT,
        SDL_LOGICAL_PRESENTATION_LETTERBOX
    );

    return true;

fail:
    video_teardown();

    return false;
}

void video_set_mouse_relative_mode(const bool enabled) {
    if (window) {
        SDL_SetWindowRelativeMouseMode(window, enabled);
    }
}

bool video_set_scene_texture(SDL_GPUTexture *texture, const int width, const int height) {
    if (!texture || width <= 0 || height <= 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot wrap scene texture with invalid texture or dimensions");
        return false;
    }

    if (!renderer) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot wrap scene texture before video initialization");
        return false;
    }

    const SDL_PropertiesID props = SDL_CreateProperties();
    if (!props) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create scene texture properties: %s", SDL_GetError());
        return false;
    }

    const bool properties_set = SDL_SetPointerProperty(props, SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER, texture)
        && SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_RGBA32)
        && SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, width)
        && SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, height);

    SDL_Texture *wrapped_texture = properties_set ? SDL_CreateTextureWithProperties(renderer, props) : NULL;
    SDL_DestroyProperties(props);

    if (!wrapped_texture) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to wrap scene target: %s", SDL_GetError());
        return false;
    }

    SDL_SetTextureBlendMode(wrapped_texture, SDL_BLENDMODE_NONE);

    if (scene_texture) {
        SDL_DestroyTexture(scene_texture);
    }

    scene_texture = wrapped_texture;

    return true;
}

void video_destroy_scene_texture(void) {
    if (scene_texture) {
        SDL_DestroyTexture(scene_texture);
        scene_texture = NULL;
    }
}

void video_teardown(void) {
    video_set_mouse_relative_mode(false);

    gpu_device_wait_idle(gpu);
    video_destroy_scene_texture();
    if (renderer) SDL_DestroyRenderer(renderer);
    gpu_device_destroy(gpu);
    if (window) SDL_DestroyWindow(window);

    SDL_QuitSubSystem(SDL_INIT_VIDEO);

    renderer = NULL;
    gpu = NULL;
    window = NULL;
}

GpuDevice * video_internal_get_gpu(void) {
    return gpu;
}

SDL_GPUDevice *video_internal_get_device(void) {
    return gpu_device_handle(gpu);
}

SDL_Renderer *video_internal_get_renderer(void) {
    return renderer;
}

SDL_Texture *video_internal_get_scene_texture(void) {
    return scene_texture;
}

int video_get_width(void) {
    return VIDEO_WIDTH;
}

int video_get_height(void) {
    return VIDEO_HEIGHT;
}
