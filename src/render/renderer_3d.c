//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include <SDL3/SDL.h>

#include "render/video.h"
#include "render/video_internal.h"
#include "render/renderer_3d.h"
#include "render/raycast_fallback.h"
#include "render/gpu/gpu_resources.h"
#include "render/gpu/gpu_upload.h"
#include "render/gpu/passes.h"
#include "render/gpu/scene.h"
#include "render/gpu/texture.h"

static const Uint32 load_upload_capacity = 4u * 1024u * 1024u;   // tile + sprite arrays ~2.75 MB, map 1.3 KB

static bool depth_view = false;

// load batch: textures and passes stage their static data, then one copy pass and one submit.
// No fence before the first frame: SDL starts submissions in order and tracks resource use itself.
static bool load_gpu_resources(GpuDevice * gpu, const int scene_width) {
    GpuUploader * uploader = gpu_uploader_create(gpu, &(GpuUploaderDesc) {
        .capacity = load_upload_capacity,
        .debug_name = "load uploads"
    });
    if (!uploader) return false;

    SDL_GPUCommandBuffer * cmd = SDL_AcquireGPUCommandBuffer(gpu_device_handle(gpu));
    if (!cmd) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to acquire load command buffer: %s", SDL_GetError());
        gpu_uploader_destroy(uploader);
        return false;
    }

    // passes draw into the scene targets, so their pipelines take the scene's formats
    const PassTargetFormats scene_targets = scene_get_target_formats();

    gpu_debug_group_push(cmd, "load uploads");
    bool ok = gpu_uploader_begin(uploader) &&
              texture_init(gpu, uploader) &&
              passes_init(gpu, scene_width, &scene_targets, uploader) &&
              gpu_uploader_flush(uploader, cmd);
    gpu_debug_group_pop(cmd);

    if (ok) {
        ok = SDL_SubmitGPUCommandBuffer(cmd);
        if (!ok) SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to submit load uploads: %s", SDL_GetError());
    } else {
        SDL_CancelGPUCommandBuffer(cmd);
    }

    // safe right after submit: SDL keeps the transfer buffer alive until the GPU is done with it
    gpu_uploader_destroy(uploader);
    return ok;
}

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

    if (!load_gpu_resources(gpu, scene_width)) {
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

unsigned int renderer_3d_get_upload_bytes(void) {
    return video_internal_get_gpu() ? scene_get_upload_bytes() : 0;
}
