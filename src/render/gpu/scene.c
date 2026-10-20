//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include "render/gpu/scene.h"
#include "render/gpu/scene_internal.h"
#include "render/gpu/pipeline/sprite_stage.h"
#include "render/gpu/pipeline/world_stage.h"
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
static SDL_GPUSampler *sampler = NULL;

typedef struct {
    float pos_dir[4];
    float plane_screen[4];
    float projection[4];
    Sint32 surfaces[4];
} CameraUniforms;

_Static_assert(sizeof(CameraUniforms) == 64, "CameraUniforms must match camera.glsl std140 layout");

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

    sampler = SDL_CreateGPUSampler(device, &(SDL_GPUSamplerCreateInfo) {
        .min_filter = SDL_GPU_FILTER_NEAREST,
        .mag_filter = SDL_GPU_FILTER_NEAREST,
        .mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST,
        .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE
    });
    if (!sampler) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create scene sampler: %s", SDL_GetError());
        scene_teardown();
        return false;
    }

    if (!world_stage_init(device) || !sprite_stage_init(device)) {
        scene_teardown();
        return false;
    }

    return true;
}

void scene_teardown(void) {
    if (device) {
        sprite_stage_teardown(device);
        world_stage_teardown(device);
        if (sampler) SDL_ReleaseGPUSampler(device, sampler);
        if (color_texture) SDL_ReleaseGPUTexture(device, color_texture);
        if (depth_texture) SDL_ReleaseGPUTexture(device, depth_texture);
    }

    color_texture = NULL;
    depth_texture = NULL;
    device = NULL;
    depth_format = SDL_GPU_TEXTUREFORMAT_INVALID;
    sampler = NULL;
}

bool scene_render(const FrameView *view) {
    if (!device || !color_texture || !depth_texture || !view) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot render scene without initialized targets and a frame view");
        return false;
    }

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
    if (!cmd) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to acquire scene command buffer: %s", SDL_GetError());
        return false;
    }

    const CameraUniforms camera = get_camera_uniforms(view);
    SDL_PushGPUVertexUniformData(cmd, 0, &camera, sizeof(camera));
    SDL_PushGPUFragmentUniformData(cmd, 0, &camera, sizeof(camera));

    Uint32 sprite_count = 0;
    if (!sprite_stage_upload(device, cmd, &sprite_count)) {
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
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to begin scene render pass: %s", SDL_GetError());
        SDL_CancelGPUCommandBuffer(cmd);
        return false;
    }

    world_stage_record(pass);
    sprite_stage_record(pass, sprite_count);
    SDL_EndGPURenderPass(pass);

    if (!SDL_SubmitGPUCommandBuffer(cmd)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to submit scene command buffer: %s", SDL_GetError());
        return false;
    }
    return true;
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

SDL_GPUSampler *scene_internal_get_sampler(void) {
    return sampler;
}