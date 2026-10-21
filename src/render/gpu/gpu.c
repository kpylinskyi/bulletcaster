//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#include "render/gpu/gpu.h"

#include <SDL3/SDL.h>

#include <stddef.h>

void *gpu_map_transfer_buffer(SDL_GPUDevice *device, SDL_GPUTransferBuffer *transfer, const bool cycle) {
    if (!device || !transfer) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot map a transfer buffer without a device and buffer");
        return NULL;
    }

    void *data = SDL_MapGPUTransferBuffer(device, transfer, cycle);
    if (!data) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to map GPU transfer buffer: %s", SDL_GetError());
    }
    return data;
}

void gpu_unmap_transfer_buffer(SDL_GPUDevice *device, SDL_GPUTransferBuffer *transfer) {
    if (!device || !transfer) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot unmap a transfer buffer without a device and buffer");
        return;
    }
    SDL_UnmapGPUTransferBuffer(device, transfer);
}

SDL_GPUTexture *gpu_create_texture_2d(
    SDL_GPUDevice *device,
    const Uint32 width,
    const Uint32 height,
    const SDL_GPUTextureFormat format,
    const SDL_GPUTextureUsageFlags usage
) {
    if (!device || width == 0 || height == 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot create a 2D GPU texture with invalid device or dimensions");
        return NULL;
    }

    return SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo) {
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = format,
        .usage = usage,
        .width = width,
        .height = height,
        .layer_count_or_depth = 1,
        .num_levels = 1
    });
}

SDL_GPUTextureFormat gpu_pick_depth_format(SDL_GPUDevice *device) {
    if (!device) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot pick a depth format without a GPU device");
        return SDL_GPU_TEXTUREFORMAT_INVALID;
    }

    static const SDL_GPUTextureFormat depth_formats[] = {
        SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        SDL_GPU_TEXTUREFORMAT_D24_UNORM,
        SDL_GPU_TEXTUREFORMAT_D16_UNORM
    };

    for (size_t i = 0; i < sizeof(depth_formats) / sizeof(depth_formats[0]); ++i) {
        if (SDL_GPUTextureSupportsFormat(
            device,
            depth_formats[i],
            SDL_GPU_TEXTURETYPE_2D,
            SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET
        )) {
            return depth_formats[i];
        }
    }

    SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU device does not support a usable depth texture format");
    return SDL_GPU_TEXTUREFORMAT_INVALID;
}

static SDL_GPUCopyPass *gpu_begin_copy_pass(SDL_GPUCommandBuffer *cmd) {
    if (!cmd) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot begin a GPU copy pass without a command buffer");
        return NULL;
    }

    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(cmd);
    if (!copy) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to begin GPU copy pass: %s", SDL_GetError());
    }
    return copy;
}

static void gpu_end_copy_pass(SDL_GPUCopyPass *copy) {
    if (!copy) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot end a missing GPU copy pass");
        return;
    }
    SDL_EndGPUCopyPass(copy);
}

bool gpu_upload_buffer(
    SDL_GPUCommandBuffer *cmd,
    SDL_GPUTransferBuffer *transfer,
    SDL_GPUBuffer *buffer,
    const Uint32 transfer_offset,
    const Uint32 buffer_offset,
    const Uint32 size,
    const bool cycle
) {
    if (!cmd || !transfer || !buffer || size == 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot upload a GPU buffer with invalid arguments");
        return false;
    }

    SDL_GPUCopyPass *copy = gpu_begin_copy_pass(cmd);
    if (!copy) return false;

    SDL_UploadToGPUBuffer(copy,
        &(SDL_GPUTransferBufferLocation) { .transfer_buffer = transfer, .offset = transfer_offset },
        &(SDL_GPUBufferRegion) { .buffer = buffer, .offset = buffer_offset, .size = size },
        cycle);
    gpu_end_copy_pass(copy);
    return true;
}

bool gpu_upload_texture_layers(
    SDL_GPUDevice *device,
    SDL_GPUTransferBuffer *transfer,
    SDL_GPUTexture *texture,
    const Uint32 layer_size,
    const Uint32 layer_count,
    const Uint32 layer_width,
    const Uint32 layer_height,
    const bool cycle
) {
    if (!device || !transfer || !texture || layer_size == 0 || layer_count == 0 ||
        layer_width == 0 || layer_height == 0 ||
        layer_count > UINT32_MAX / layer_size) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot upload GPU texture layers with invalid arguments");
        return false;
    }

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
    if (!cmd) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to acquire command buffer for texture upload: %s", SDL_GetError());
        return false;
    }

    SDL_GPUCopyPass *copy = gpu_begin_copy_pass(cmd);
    if (!copy) {
        SDL_CancelGPUCommandBuffer(cmd);
        return false;
    }

    for (Uint32 layer = 0; layer < layer_count; ++layer) {
        SDL_UploadToGPUTexture(copy,
            &(SDL_GPUTextureTransferInfo) {
                .transfer_buffer = transfer,
                .offset = layer * layer_size
            },
            &(SDL_GPUTextureRegion) {
                .texture = texture,
                .layer = layer,
                .w = layer_width,
                .h = layer_height,
                .d = 1
            },
            cycle);
    }

    gpu_end_copy_pass(copy);

    if (!SDL_SubmitGPUCommandBuffer(cmd)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to submit texture upload: %s", SDL_GetError());
        return false;
    }
    return true;
}
