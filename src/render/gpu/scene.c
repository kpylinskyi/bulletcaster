//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include "render/gpu/scene.h"
#include "render/gpu/scene_internal.h"
#include "render/gpu/passes/sprite_pass.h"
#include "render/gpu/passes/world_pass.h"
#include "render/uniforms/camera_uniforms.h"
#include "world/tile.h"
#include "world/world.h"

#include <SDL3/SDL.h>

static const float raycast_depth_far = 256.0f;
static const TileTextureId raycast_ceiling_tile = TILE_BLUE_BRICK_LIGHT;
static const TileTextureId raycast_floor_tile = TILE_ROCK_DARK;

static SDL_GPUDevice *device = NULL;
static SDL_GPUTexture *color_texture = NULL;
static SDL_GPUTexture *depth_texture = NULL;
static SDL_GPUTextureFormat depth_format = SDL_GPU_TEXTUREFORMAT_INVALID;

static bool render_failed = false;

static CameraUniforms get_camera_uniforms(const FrameView *view) {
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
        SDL_WaitForGPUIdle(device);
        if (depth_texture) SDL_ReleaseGPUTexture(device, depth_texture);
        if (color_texture) SDL_ReleaseGPUTexture(device, color_texture);
    }

    color_texture = NULL;
    depth_texture = NULL;
    device = NULL;
    depth_format = SDL_GPU_TEXTUREFORMAT_INVALID;
}

bool scene_render(const FrameView *view) {
    if (!device || !color_texture || !depth_texture || !view) {
        log_render_failure("Cannot render scene without initialized targets and a frame view", NULL);
        return false;
    }

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
    if (!cmd) {
        log_render_failure("Failed to acquire scene command buffer", SDL_GetError());
        return false;
    }

    const CameraUniforms camera = get_camera_uniforms(view);
    SDL_PushGPUVertexUniformData(cmd, 0, &camera, sizeof(camera));
    SDL_PushGPUFragmentUniformData(cmd, 0, &camera, sizeof(camera));

    Uint32 sprite_count = 0;
    if (!sprite_pass_upload(device, cmd, &sprite_count)) {
        log_render_failure("Failed to upload sprite instances", SDL_GetError());
        SDL_CancelGPUCommandBuffer(cmd);
        return false;
    }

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
        log_render_failure("Failed to begin scene render pass", SDL_GetError());
        SDL_CancelGPUCommandBuffer(cmd);
        return false;
    }

    world_pass_record(pass);
    sprite_pass_record(pass, sprite_count);
    SDL_EndGPURenderPass(pass);

    if (!SDL_SubmitGPUCommandBuffer(cmd)) {
        log_render_failure("Failed to submit scene command buffer", SDL_GetError());
        return false;
    }

    render_failed = false;
    return true;
}

SDL_GPUTexture *scene_internal_get_color_texture(void) {
    return color_texture;
}

SDL_GPUTextureFormat scene_internal_get_depth_format(void) {
    return depth_format;
}