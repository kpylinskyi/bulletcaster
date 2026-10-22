//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include <SDL3/SDL.h>

#include "render/video.h"
#include "render/video_internal.h"
#include "render/renderer_3d.h"
#include "render/raycast_fallback.h"
#include "render/gpu/passes.h"
#include "render/gpu/scene.h"
#include "render/gpu/texture.h"

static bool depth_view = false;

static bool init_fallback(const int scene_width, const int scene_height) {
    if (!raycast_fallback_init(scene_width, scene_height) ||
        !video_create_scene_texture(scene_width, scene_height)) {
        renderer_3d_teardown();
        return false;
    }

    return true;
}

bool renderer_3d_init(void) {
    const int scene_width = video_get_width();
    const int scene_height = video_get_height();

    GpuDevice * gpu = video_internal_get_gpu();
    if (!gpu) {
        return init_fallback(scene_width, scene_height);
    }

    if (!scene_init(gpu, scene_width, scene_height)) {
        renderer_3d_teardown();
        return false;
    }

    if (!texture_init(gpu)) {
        renderer_3d_teardown();
        return false;
    }

    // passes draw into the scene targets, so their pipelines take the scene's formats
    const PassTargetFormats scene_targets = scene_get_target_formats();
    if (!passes_init(gpu, scene_width, &scene_targets)) {
        renderer_3d_teardown();
        return false;
    }

    if (!video_set_scene_texture(scene_get_color_texture(), scene_width, scene_height)) {
        renderer_3d_teardown();
        return false;
    }

    return true;
}

void renderer_3d_teardown(void) {
    // The SDL wrapper retains a reference to the scene GPU texture.
    video_destroy_scene_texture();

    scene_teardown();
    passes_teardown();
    texture_teardown();
    raycast_fallback_teardown();
}

bool renderer_3d_render(const FrameView *view) {
    if (!video_internal_get_gpu()) {
        return raycast_fallback_render(view, depth_view);
    }

    return scene_render(view, depth_view);
}

void renderer_3d_set_depth_view(const bool enabled) {
    depth_view = enabled;
}

bool renderer_3d_get_depth_view(void) {
    return depth_view;
}
