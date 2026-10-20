//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include <SDL3/SDL.h>

#include "render/video.h"
#include "render/video_internal.h"
#include "render/renderer.h"
#include "render/frame_view.h"
#include "render/gpu/pipeline/pipeline.h"
#include "render/gpu/scene.h"
#include "render/gpu/scene_internal.h"
#include "render/gpu/texture.h"

bool renderer_init(void) {
    SDL_GPUDevice *device = video_internal_get_device();
    if (!device) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot initialize raycaster without a GPU device");
        return false;
    }

    if (!scene_init(device, video_get_width(), video_get_height())) {
        renderer_teardown();
        return false;
    }

    if (!texture_init()) {
        renderer_teardown();
        return false;
    }

    if (!pipeline_init(device)) {
        renderer_teardown();
        return false;
    }

    if (!video_set_scene_texture(scene_internal_get_color_texture())) {
        renderer_teardown();
        return false;
    }

    return true;
}

void renderer_teardown(void) {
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

void renderer_render(void) {
    const FrameView view = frame_view_build();
    if (scene_render(&view)) {
        video_set_view_transform(view.roll, view.shear);
    }
}

void renderer_present(void) {
    video_present();
}
