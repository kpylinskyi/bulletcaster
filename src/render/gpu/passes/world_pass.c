#include "render/gpu/passes/world_pass.h"

#include <SDL3/SDL.h>

#include "render/gpu/passes/pipeline_internal.h"
#include "render/gpu/texture_internal.h"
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

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
    if (!cmd) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to acquire command buffer for map upload: %s", SDL_GetError());
        SDL_ReleaseGPUTransferBuffer(device, transfer);
        return false;
    }

    SDL_GPUCopyPass *copy = gpu_begin_copy_pass(cmd);
    if (!copy) {
        SDL_CancelGPUCommandBuffer(cmd);
        SDL_ReleaseGPUTransferBuffer(device, transfer);
        return false;
    }

    SDL_UploadToGPUTexture(copy,
        &(SDL_GPUTextureTransferInfo) { .transfer_buffer = transfer },
        &(SDL_GPUTextureRegion) { .texture = map_texture, .w = MAP_W, .h = MAP_H, .d = 1 },
        false);

    gpu_end_copy_pass(copy);

    const bool submitted = SDL_SubmitGPUCommandBuffer(cmd);
    if (!submitted) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to submit map upload: %s", SDL_GetError());
    }

    SDL_ReleaseGPUTransferBuffer(device, transfer);
    return submitted;
}

bool world_pass_init(SDL_GPUDevice *device, const SDL_GPUTextureFormat depth_format) {
    if (!device) return false;

    pipeline = pipeline_internal_create(device,
        "world.vert", (ShaderResources) {0},
        "world.frag", (ShaderResources) { .samplers = 2, .uniform_buffers = 1 },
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
        world_pass_teardown(device);
        return false;
    }

    return true;
}

void world_pass_teardown(SDL_GPUDevice *device) {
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
    SDL_BindGPUFragmentSamplers(pass, 0, (SDL_GPUTextureSamplerBinding[]) {
        { .texture = map_texture, .sampler = sampler },
        { .texture = texture_internal_get_tiles(), .sampler = sampler }
    }, 2);
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
}