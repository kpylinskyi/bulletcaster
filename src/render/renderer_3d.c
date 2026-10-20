//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include <SDL3/SDL.h>

#include "render/video.h"
#include "render/video_internal.h"
#include "render/renderer_3d.h"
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

    const int scene_width = video_get_width();
    const int scene_height = video_get_height();

    if (!scene_init(device, scene_width, scene_height)) {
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

    if (!video_set_scene_texture(scene_internal_get_color_texture(), scene_width, scene_height)) {
        renderer_3d_teardown();
        return false;
    }

    return true;
}

void renderer_3d_teardown(void) {
    // The SDL wrapper retains a reference to the scene GPU texture.
    video_destroy_scene_texture();

    scene_teardown();
    pipeline_teardown();
    texture_teardown();
}

bool renderer_3d_render(const FrameView *view) {
    return scene_render(view);
}
