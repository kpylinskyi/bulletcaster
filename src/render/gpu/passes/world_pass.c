//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#include "render/gpu/passes/world_pass.h"

#include <SDL3/SDL.h>

#include "bindings.h"
#include "render/gpu/passes.h"
#include "render/gpu/texture.h"
#include "render/gpu/gpu.h"
#include "world/world.h"

static SDL_GPUGraphicsPipeline *pipeline = NULL;
static SDL_GPUTexture *map_texture = NULL;
static SDL_GPUSampler *sampler = NULL;

static bool upload_world_map(SDL_GPUDevice *device) {
    map_texture = SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo) {
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = SDL_GPU_TEXTUREFORMAT_R8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = MAP_W,
        .height = MAP_H,
        .layer_count_or_depth = 1,
        .num_levels = 1
    });

    if (!map_texture) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create map texture: %s", SDL_GetError());
        return false;
    }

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
        SDL_ReleaseGPUTransferBuffer(device, transfer);
        return false;
    }

    for (int y = 0; y < MAP_H; ++y) {
        for (int x = 0; x < MAP_W; ++x) {
            cells[y * MAP_W + x] = (Uint8) world_get_map(x, y);
        }
    }

    gpu_unmap_transfer_buffer(device, transfer);

    if (!gpu_upload_texture_layers(
        device, transfer, map_texture, MAP_W * MAP_H, 1, MAP_W, MAP_H, false)) {
        SDL_ReleaseGPUTransferBuffer(device, transfer);
        return false;
    }

    SDL_ReleaseGPUTransferBuffer(device, transfer);
    return true;
}

bool world_pass_init(GpuDevice *gpu, const SDL_GPUTextureFormat depth_format) {
    SDL_GPUDevice *device = gpu_device_handle(gpu);
    if (!device) return false;

    pipeline = passes_create_graphics_pipeline(device,
        "world.vert", (ShaderResources) {
            .samplers        = BC_WORLD_VS_SAMPLERS,
            .storage_buffers = BC_WORLD_VS_STORAGE_BUFFERS,
            .uniform_buffers = BC_WORLD_VS_UNIFORM_BUFFERS
        },
        "world.frag", (ShaderResources) {
            .samplers        = BC_WORLD_FS_SAMPLERS,
            .storage_buffers = BC_WORLD_FS_STORAGE_BUFFERS,
            .uniform_buffers = BC_WORLD_FS_UNIFORM_BUFFERS
        },
        SDL_GPU_COMPAREOP_ALWAYS,
        depth_format);

    sampler = SDL_CreateGPUSampler(device, &(SDL_GPUSamplerCreateInfo) {
        .min_filter = SDL_GPU_FILTER_NEAREST,
        .mag_filter = SDL_GPU_FILTER_NEAREST,
        .mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST,
        .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE
    });

    if (!pipeline || !sampler || !upload_world_map(device)) {
        if (!sampler) {
            SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create world sampler: %s", SDL_GetError());
        }
        world_pass_teardown(gpu);
        return false;
    }

    return true;
}

void world_pass_teardown(GpuDevice *gpu) {
    SDL_GPUDevice *device = gpu_device_handle(gpu);
    if (device) {
        if (pipeline) SDL_ReleaseGPUGraphicsPipeline(device, pipeline);
        if (map_texture) SDL_ReleaseGPUTexture(device, map_texture);
        if (sampler) SDL_ReleaseGPUSampler(device, sampler);
    }

    pipeline = NULL;
    map_texture = NULL;
    sampler = NULL;
}

void world_pass_record(SDL_GPURenderPass *pass) {
    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    SDL_BindGPUFragmentSamplers(pass, 0, (SDL_GPUTextureSamplerBinding[BC_WORLD_FS_SAMPLERS]) {
        [BC_WORLD_FS_TEX_MAP]   = { .texture = map_texture, .sampler = sampler },
        [BC_WORLD_FS_TEX_TILES] = { .texture = texture_get_tiles(), .sampler = sampler }
    }, BC_WORLD_FS_SAMPLERS);
    SDL_DrawGPUPrimitives(pass, BC_WORLD_VERTEX_COUNT, 1, 0, 0);
}