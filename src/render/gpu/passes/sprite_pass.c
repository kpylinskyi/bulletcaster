//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#include "render/gpu/passes/sprite_pass.h"

#include <SDL3/SDL.h>

#include "bindings.h"
#include "render/gpu/gpu_pipeline.h"
#include "render/gpu/texture.h"
#include "render/gpu/gpu.h"
#include "render/gpu/gpu_resources.h"
#include "render/gpu_types.h"
#include "world/sprite.h"
#include "world/tile.h"
#include "world/world.h"

static const GpuShaderDesc sprite_vs = {
    .name = "sprite.vert",
    .stage = SDL_GPU_SHADERSTAGE_VERTEX,
    .samplers = BC_SPRITE_VS_SAMPLERS,
    .storage_buffers = BC_SPRITE_VS_STORAGE_BUFFERS,
    .uniform_buffers = BC_SPRITE_VS_UNIFORM_BUFFERS
};

static const GpuShaderDesc sprite_fs = {
    .name = "sprite.frag",
    .stage = SDL_GPU_SHADERSTAGE_FRAGMENT,
    .samplers = BC_SPRITE_FS_SAMPLERS,
    .storage_buffers = BC_SPRITE_FS_STORAGE_BUFFERS,
    .uniform_buffers = BC_SPRITE_FS_UNIFORM_BUFFERS
};

static SDL_GPUGraphicsPipeline *pipeline = NULL;
static SDL_GPUBuffer *instance_buffer = NULL;
static SDL_GPUTransferBuffer *instance_transfer = NULL;
static SDL_GPUSampler *sampler = NULL;
static int instance_capacity = 0;

bool sprite_pass_init(const GpuDevice * gpu, const PassTargetFormats * targets) {
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (!device || !targets) return false;

    // transparent texels are discarded in the shader, so sprites stay opaque and write depth
    pipeline = gpu_pipeline_create(gpu, &(GpuGraphicsPipelineDesc) {
        .vertex = &sprite_vs,
        .fragment = &sprite_fs,
        .cull = SDL_GPU_CULLMODE_NONE,
        .color_format = targets->color,
        .blend = { .enable_blend = false },     // opaque
        .depth_format = targets->depth,
        .depth = { .test = true, .write = true, .compare = SDL_GPU_COMPAREOP_LESS },
        .debug_name = "sprites"
    });
    sampler = gpu_device_sampler(gpu, GPU_SAMPLER_POINT_CLAMP);
    if (!pipeline || !sampler) {
        sprite_pass_teardown(gpu);
        return false;
    }

    instance_capacity = world_get_sprites_count();
    if (instance_capacity > 0) {
        const Uint32 size = (Uint32) instance_capacity * (Uint32) sizeof(SpriteInstance);
        instance_buffer = gpu_buffer_create(gpu, &(GpuBufferDesc) {
            .usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ,
            .size = size,
            .debug_name = "sprite instances"
        });
        instance_transfer = SDL_CreateGPUTransferBuffer(device, &(SDL_GPUTransferBufferCreateInfo) {
            .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
            .size = size
        });
        if (!instance_transfer) {
            SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create sprite instance transfer buffer: %s", SDL_GetError());
        }
        if (!instance_buffer || !instance_transfer) {
            sprite_pass_teardown(gpu);
            return false;
        }
    }

    return true;
}

void sprite_pass_teardown(const GpuDevice * gpu) {
    gpu_pipeline_release(gpu, &pipeline);
    gpu_buffer_release(gpu, &instance_buffer);
    gpu_transfer_buffer_release(gpu, &instance_transfer);
    sampler = NULL;
    instance_capacity = 0;
}

bool sprite_pass_upload(const GpuDevice * gpu, SDL_GPUCommandBuffer *cmd, Uint32 *instance_count) {
    SDL_GPUDevice *device = gpu_device_handle(gpu);
    if (!device || !cmd || !instance_count) return false;
    *instance_count = 0;
    if (instance_capacity <= 0) return true;

    SpriteInstance *instances = gpu_map_transfer_buffer(device, instance_transfer, true);
    if (!instances) {
        return false;
    }

    Uint32 count = 0;
    for (int i = 0; i < instance_capacity; ++i) {
        const Sprite sprite = world_get_sprite(i);
        const int texture_width = texture_get_sprite_width(sprite.texture);
        const int texture_height = texture_get_sprite_height(sprite.texture);
        if (texture_width <= 0 || texture_height <= 0) continue;

        instances[count++] = (SpriteInstance) {
            .world = {
                (float) sprite.x,
                (float) sprite.y,
                (float) texture_width / TILE_TEXTURE_WIDTH,
                (float) texture_height / TILE_TEXTURE_HEIGHT
            },
            .texture = {
                (float) texture_width,
                (float) texture_height,
                (float) sprite.texture,
                0.0f
            }
        };
    }

    gpu_unmap_transfer_buffer(device, instance_transfer);
    if (count == 0) return true;

    if (!gpu_upload_buffer(cmd, instance_transfer, instance_buffer, 0, 0,
        count * (Uint32) sizeof(SpriteInstance), true)) {
        return false;
    }
    *instance_count = count;
    return true;
}

void sprite_pass_record(SDL_GPURenderPass *pass, const Uint32 instance_count) {
    if (instance_count == 0) return;

    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    SDL_BindGPUVertexStorageBuffers(pass, BC_SPRITE_VS_SBO_INSTANCES, &instance_buffer, 1);
    SDL_BindGPUFragmentSamplers(pass, BC_SPRITE_FS_TEX_SPRITES, &(SDL_GPUTextureSamplerBinding) {
        .texture = texture_get_sprites(),
        .sampler = sampler
    }, 1);
    SDL_DrawGPUPrimitives(pass, BC_SPRITE_VERTEX_COUNT, instance_count, 0, 0);
}
