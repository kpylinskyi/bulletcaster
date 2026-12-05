//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include "render/gpu/scene.h"
#include "bindings.h"
#include "render/gpu/gpu_resources.h"
#include "render/gpu/gpu_upload.h"
#include "render/gpu/passes/sprite_pass.h"
#include "render/gpu/passes/world_pass.h"
#include "render/gpu_types.h"
#include "world/tile.h"
#include "world/world.h"

#include <SDL3/SDL.h>

static const float raycast_depth_far = 256.0f;
static const TileTextureId raycast_ceiling_tile = TILE_BLUE_BRICK_LIGHT;
static const TileTextureId raycast_floor_tile = TILE_ROCK_DARK;

static const SDL_GPUTextureFormat scene_color_format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
static const Uint32 frame_upload_capacity = 64u * 1024u;   // sprite instances ~1.6 KB, room for debug text

static GpuDevice * gpu = NULL;
static SDL_GPUTexture *color_texture = NULL;
static SDL_GPUTexture *depth_texture = NULL;
static GpuUploader *frame_uploader = NULL;

static bool render_failed = false;

static CameraUniforms get_camera_uniforms(const FrameView *view, const bool depth_view) {
    return (CameraUniforms) {
        .pos_dir = {
            (float) view->pos_x, (float) view->pos_y,
            (float) view->dir_x, (float) view->dir_y
        },
        .plane_screen = {
            (float) view->plane_x, (float) view->plane_y,
            (float) view->width, (float) view->height
        },
        .projection = {
            (float) view->camera_height,
            (float) view->focal_length,
            (float) view->horizon_y,
            raycast_depth_far
        },
        .surfaces = {
            raycast_ceiling_tile,
            raycast_floor_tile,
            MAP_W,
            MAP_H
        },
        .debug = {
            depth_view ? 1 : 0,
            0,
            0,
            0
        }
    };
}

static void log_render_failure(const char *message, const char *details) {
    if (render_failed) return;

    if (details) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "%s: %s", message, details);
    } else {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "%s", message);
    }

    render_failed = true;
}

bool scene_init(GpuDevice * gpu_device, const int width, const int height) {
    if (!gpu_device || width <= 0 || height <= 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot initialize scene targets with invalid device or dimensions");
        return false;
    }

    if (gpu || color_texture || depth_texture || frame_uploader) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Scene targets are already initialized");
        return false;
    }

    gpu = gpu_device;

    color_texture = gpu_texture_create(gpu, &(GpuTextureDesc) {
        .format = scene_color_format,
        .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = (Uint32) width,
        .height = (Uint32) height,
        .debug_name = "scene color"
    });
    depth_texture = gpu_texture_create(gpu, &(GpuTextureDesc) {
        .format = gpu_device_depth_format(gpu),
        .usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
        .width = (Uint32) width,
        .height = (Uint32) height,
        .debug_name = "scene depth"
    });
    frame_uploader = gpu_uploader_create(gpu, &(GpuUploaderDesc) {
        .capacity = frame_upload_capacity,
        .debug_name = "frame uploads"
    });
    if (!color_texture || !depth_texture || !frame_uploader) {
        scene_teardown();
        return false;
    }

    return true;
}

PassTargetFormats scene_get_target_formats(void) {
    return (PassTargetFormats) {
        .color = scene_color_format,
        .depth = gpu_device_depth_format(gpu)   // INVALID before scene_init
    };
}

void scene_teardown(void) {
    gpu_uploader_destroy(frame_uploader);
    frame_uploader = NULL;
    gpu_texture_release(gpu, &depth_texture);
    gpu_texture_release(gpu, &color_texture);
    gpu = NULL;
}

bool scene_render(const FrameView *view, const bool depth_view) {
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (!device || !color_texture || !depth_texture || !view) {
        log_render_failure("Cannot render scene without initialized targets and a frame view", NULL);
        return false;
    }

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
    if (!cmd) {
        log_render_failure("Failed to acquire scene command buffer", SDL_GetError());
        return false;
    }

    const CameraUniforms camera = get_camera_uniforms(view, depth_view);
    SDL_PushGPUVertexUniformData(cmd, BC_UBO_CAMERA, &camera, sizeof(camera));
    SDL_PushGPUFragmentUniformData(cmd, BC_UBO_CAMERA, &camera, sizeof(camera));

    // every upload of the frame goes through one copy pass, before any render pass
    Uint32 sprite_count = 0;
    gpu_debug_group_push(cmd, "uploads");
    if (!gpu_uploader_begin(frame_uploader)) {
        gpu_debug_group_pop(cmd);
        log_render_failure("Failed to begin frame uploads", NULL);
        SDL_CancelGPUCommandBuffer(cmd);
        return false;
    }
    sprite_pass_prepare(frame_uploader, &sprite_count);     // on failure the uploader logged why; draw without sprites
    const bool flushed = gpu_uploader_flush(frame_uploader, cmd);     // always after begin: unmaps the buffer
    gpu_debug_group_pop(cmd);
    if (!flushed) {
        log_render_failure("Failed to flush frame uploads", NULL);
        SDL_CancelGPUCommandBuffer(cmd);
        return false;
    }

    gpu_debug_group_push(cmd, "columns");
    const bool columns_recorded = world_pass_record_columns(cmd);
    gpu_debug_group_pop(cmd);
    if (!columns_recorded) {
        log_render_failure("Failed to begin column render pass", SDL_GetError());
        SDL_CancelGPUCommandBuffer(cmd);
        return false;
    }

    gpu_debug_group_push(cmd, "scene");

    SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(cmd,
        &(SDL_GPUColorTargetInfo) {
            .texture = color_texture,
            .load_op = SDL_GPU_LOADOP_DONT_CARE,
            .store_op = SDL_GPU_STOREOP_STORE
        },
        1,
        &(SDL_GPUDepthStencilTargetInfo) {
            .texture = depth_texture,
            .clear_depth = 1.0f,
            .load_op = SDL_GPU_LOADOP_CLEAR,
            .store_op = SDL_GPU_STOREOP_DONT_CARE,
            .stencil_load_op = SDL_GPU_LOADOP_DONT_CARE,
            .stencil_store_op = SDL_GPU_STOREOP_DONT_CARE
        });
    if (!pass) {
        gpu_debug_group_pop(cmd);
        log_render_failure("Failed to begin scene render pass", SDL_GetError());
        SDL_CancelGPUCommandBuffer(cmd);
        return false;
    }

    gpu_debug_group_push(cmd, "world");
    world_pass_record(pass);
    gpu_debug_group_pop(cmd);

    gpu_debug_group_push(cmd, "sprites");
    sprite_pass_record(pass, sprite_count);
    gpu_debug_group_pop(cmd);

    SDL_EndGPURenderPass(pass);
    gpu_debug_group_pop(cmd);

    if (!SDL_SubmitGPUCommandBuffer(cmd)) {
        log_render_failure("Failed to submit scene command buffer", SDL_GetError());
        return false;
    }

    render_failed = false;
    return true;
}

Uint32 scene_get_upload_bytes(void) {
    return gpu_uploader_last_batch_bytes(frame_uploader);
}

SDL_GPUTexture *scene_get_color_texture(void) {
    return color_texture;
}
