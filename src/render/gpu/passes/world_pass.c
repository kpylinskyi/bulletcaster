//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#include "render/gpu/passes/world_pass.h"

#include <SDL3/SDL.h>

#include "bindings.h"
#include "render/gpu/gpu_pipeline.h"
#include "render/gpu/texture.h"
#include "render/gpu/gpu.h"
#include "render/gpu/gpu_resources.h"
#include "world/world.h"

// one texel per screen column, see out_hit in shaders/columns.frag
#define COLUMN_HIT_FORMAT SDL_GPU_TEXTUREFORMAT_R32G32B32A32_FLOAT

// world.vert is a fullscreen triangle shared by the column and world pipelines
static const GpuShaderDesc world_vs = {
    .name = "world.vert",
    .stage = SDL_GPU_SHADERSTAGE_VERTEX,
    .samplers = BC_WORLD_VS_SAMPLERS,
    .storage_buffers = BC_WORLD_VS_STORAGE_BUFFERS,
    .uniform_buffers = BC_WORLD_VS_UNIFORM_BUFFERS
};

static const GpuShaderDesc columns_fs = {
    .name = "columns.frag",
    .stage = SDL_GPU_SHADERSTAGE_FRAGMENT,
    .samplers = BC_COLUMNS_FS_SAMPLERS,
    .storage_buffers = BC_COLUMNS_FS_STORAGE_BUFFERS,
    .uniform_buffers = BC_COLUMNS_FS_UNIFORM_BUFFERS
};

static const GpuShaderDesc world_fs = {
    .name = "world.frag",
    .stage = SDL_GPU_SHADERSTAGE_FRAGMENT,
    .samplers = BC_WORLD_FS_SAMPLERS,
    .storage_buffers = BC_WORLD_FS_STORAGE_BUFFERS,
    .uniform_buffers = BC_WORLD_FS_UNIFORM_BUFFERS
};

static SDL_GPUGraphicsPipeline *column_pipeline = NULL;
static SDL_GPUGraphicsPipeline *pipeline = NULL;
static SDL_GPUTexture *map_texture = NULL;
static SDL_GPUTexture *column_texture = NULL;
static SDL_GPUSampler *sampler = NULL;

static bool upload_world_map(const GpuDevice *gpu) {
    SDL_GPUDevice *device = gpu_device_handle(gpu);

    map_texture = gpu_texture_create(gpu, &(GpuTextureDesc) {
        .format = SDL_GPU_TEXTUREFORMAT_R8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = MAP_W,
        .height = MAP_H,
        .debug_name = "world map"
    });
    if (!map_texture) return false;

    SDL_GPUTransferBuffer *transfer = SDL_CreateGPUTransferBuffer(device, &(SDL_GPUTransferBufferCreateInfo) {
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = MAP_W * MAP_H
    });
    if (!transfer) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create map transfer buffer: %s", SDL_GetError());
        return false;
    }

    Uint8 *cells = gpu_map_transfer_buffer(device, transfer, false);
    if (!cells) {
        gpu_transfer_buffer_release(gpu, &transfer);
        return false;
    }

    for (int y = 0; y < MAP_H; ++y) {
        for (int x = 0; x < MAP_W; ++x) {
            cells[y * MAP_W + x] = (Uint8) world_get_map(x, y);
        }
    }

    gpu_unmap_transfer_buffer(device, transfer);

    const bool uploaded = gpu_upload_texture_layers(
        device, transfer, map_texture, MAP_W * MAP_H, 1, MAP_W, MAP_H, false);

    gpu_transfer_buffer_release(gpu, &transfer);
    return uploaded;
}

bool world_pass_init(const GpuDevice * gpu, const int column_count, const PassTargetFormats * targets) {
    SDL_GPUDevice *device = gpu_device_handle(gpu);
    if (!device || column_count <= 0 || !targets) return false;

    // its own render pass with no depth target
    column_pipeline = gpu_pipeline_create(gpu, &(GpuGraphicsPipelineDesc) {
        .vertex = &world_vs,
        .fragment = &columns_fs,
        .cull = SDL_GPU_CULLMODE_NONE,
        .color_format = COLUMN_HIT_FORMAT,
        .blend = { .enable_blend = false },     // opaque: the texels are wall-hit data, not colours
        .debug_name = "wall columns"
    });

    column_texture = gpu_texture_create(gpu, &(GpuTextureDesc) {
        .format = COLUMN_HIT_FORMAT,
        .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = (Uint32) column_count,
        .height = 1,
        .debug_name = "wall column hits"
    });

    // covers every pixel, so it always passes and writes the wall distance sprites test against
    pipeline = gpu_pipeline_create(gpu, &(GpuGraphicsPipelineDesc) {
        .vertex = &world_vs,
        .fragment = &world_fs,
        .cull = SDL_GPU_CULLMODE_NONE,
        .color_format = targets->color,
        .blend = { .enable_blend = false },     // opaque
        .depth_format = targets->depth,
        .depth = { .test = true, .write = true, .compare = SDL_GPU_COMPAREOP_ALWAYS },
        .debug_name = "world"
    });

    sampler = gpu_device_sampler(gpu, GPU_SAMPLER_POINT_CLAMP);

    if (!column_pipeline || !column_texture || !pipeline || !sampler || !upload_world_map(gpu)) {
        world_pass_teardown(gpu);
        return false;
    }

    return true;
}

void world_pass_teardown(const GpuDevice *gpu) {
    gpu_pipeline_release(gpu, &column_pipeline);
    gpu_pipeline_release(gpu, &pipeline);
    gpu_texture_release(gpu, &column_texture);
    gpu_texture_release(gpu, &map_texture);
    sampler = NULL;
}

bool world_pass_record_columns(SDL_GPUCommandBuffer *cmd) {
    SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(cmd,
        &(SDL_GPUColorTargetInfo) {
            .texture = column_texture,
            // every column is written
            .load_op = SDL_GPU_LOADOP_DONT_CARE,
            .store_op = SDL_GPU_STOREOP_STORE
        },
        1,
        NULL);
    if (!pass) return false;

    SDL_BindGPUGraphicsPipeline(pass, column_pipeline);
    SDL_BindGPUFragmentSamplers(pass, BC_COLUMNS_FS_TEX_MAP, &(SDL_GPUTextureSamplerBinding) {
        .texture = map_texture,
        .sampler = sampler
    }, BC_COLUMNS_FS_SAMPLERS);
    SDL_DrawGPUPrimitives(pass, BC_WORLD_VERTEX_COUNT, 1, 0, 0);
    SDL_EndGPURenderPass(pass);

    return true;
}

void world_pass_record(SDL_GPURenderPass *pass) {
    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    SDL_BindGPUFragmentSamplers(pass, 0, (SDL_GPUTextureSamplerBinding[BC_WORLD_FS_SAMPLERS]) {
        [BC_WORLD_FS_TEX_COLUMNS] = { .texture = column_texture, .sampler = sampler },
        [BC_WORLD_FS_TEX_TILES]   = { .texture = texture_get_tiles(), .sampler = sampler }
    }, BC_WORLD_FS_SAMPLERS);
    SDL_DrawGPUPrimitives(pass, BC_WORLD_VERTEX_COUNT, 1, 0, 0);
}
