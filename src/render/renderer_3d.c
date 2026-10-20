//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include <SDL3/SDL.h>

#include "render/video.h"
#include "render/video_internal.h"
#include "render/renderer_3d.h"
#include "render/frame_view.h"
#include "render/gpu/passes/pipeline.h"
#include "render/gpu/scene.h"
#include "render/gpu/scene_internal.h"
#include "render/gpu/texture.h"

bool renderer_3d_init(void) {
    SDL_GPUDevice *device = video_internal_get_device();
    if (!device) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot initialize raycaster without a GPU device");
        return false;
    }

    if (!scene_init(device, video_get_width(), video_get_height())) {
        renderer_3d_teardown();
        return false;
    }

    if (!texture_init()) {
        renderer_3d_teardown();
        return false;
    }

    if (!pipeline_init(device, scene_internal_get_depth_format())) {
        renderer_3d_teardown();
        return false;
    }

    if (!video_set_scene_texture(scene_internal_get_color_texture())) {
        renderer_3d_teardown();
        return false;
    }

    return true;
}

void renderer_3d_teardown(void) {
    SDL_GPUDevice *device = video_internal_get_device();

    // The SDL wrapper retains a reference to the scene GPU texture.
    video_set_scene_texture(NULL);

    if (device) {
        SDL_WaitForGPUIdle(device);
    }

    pipeline_teardown();
    texture_teardown();
    scene_teardown();
}

bool renderer_3d_render(FrameView *out_view) {
    if (!out_view) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot render scene without a frame view output");
        return false;
    }

    const FrameView view = frame_view_build();
    if (!scene_render(&view)) return false;

    *out_view = view;
    return true;
}
