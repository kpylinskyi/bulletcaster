//
// Created by Kyrylo Pylinskyi on 21/10/2026.
//

#include "render/gpu/gpu_resources.h"

#include <SDL3/SDL.h>

static const char * gpu_name_or_unnamed(const char * name) {
    return name ? name : "unnamed";
}

SDL_GPUTexture * gpu_texture_create(const GpuDevice * gpu, const GpuTextureDesc * desc) {
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (!device || !desc || desc->width == 0 || desc->height == 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot create texture '%s' with invalid device or size",
            gpu_name_or_unnamed(desc ? desc->debug_name : NULL));
        return NULL;
    }

    SDL_GPUTexture * texture = SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo) {
        .type = desc->type,
        .format = desc->format,
        .usage = desc->usage,
        .width = desc->width,
        .height = desc->height,
        .layer_count_or_depth = desc->layers ? desc->layers : 1,
        .num_levels = 1
    });
    if (!texture) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create texture '%s': %s",
            gpu_name_or_unnamed(desc->debug_name), SDL_GetError());
        return NULL;
    }

    if (desc->debug_name) SDL_SetGPUTextureName(device, texture, desc->debug_name);
    return texture;
}

SDL_GPUBuffer * gpu_buffer_create(const GpuDevice * gpu, const GpuBufferDesc * desc) {
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (!device || !desc || desc->size == 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot create buffer '%s' with invalid device or size",
            gpu_name_or_unnamed(desc ? desc->debug_name : NULL));
        return NULL;
    }

    SDL_GPUBuffer * buffer = SDL_CreateGPUBuffer(device, &(SDL_GPUBufferCreateInfo) {
        .usage = desc->usage,
        .size = desc->size
    });
    if (!buffer) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create buffer '%s': %s",
            gpu_name_or_unnamed(desc->debug_name), SDL_GetError());
        return NULL;
    }

    if (desc->debug_name) SDL_SetGPUBufferName(device, buffer, desc->debug_name);
    return buffer;
}

void gpu_debug_group_push(SDL_GPUCommandBuffer * cmd, const char * name) {
    if (cmd && name) SDL_PushGPUDebugGroup(cmd, name);
}

void gpu_debug_group_pop(SDL_GPUCommandBuffer * cmd) {
    if (cmd) SDL_PopGPUDebugGroup(cmd);
}

void gpu_texture_release(const GpuDevice * gpu, SDL_GPUTexture ** texture) {
    if (!texture || !*texture) return;
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (device) SDL_ReleaseGPUTexture(device, *texture);
    *texture = NULL;
}

void gpu_buffer_release(const GpuDevice * gpu, SDL_GPUBuffer ** buffer) {
    if (!buffer || !*buffer) return;
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (device) SDL_ReleaseGPUBuffer(device, *buffer);
    *buffer = NULL;
}

void gpu_transfer_buffer_release(const GpuDevice * gpu, SDL_GPUTransferBuffer ** transfer) {
    if (!transfer || !*transfer) return;
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (device) SDL_ReleaseGPUTransferBuffer(device, *transfer);
    *transfer = NULL;
}

void gpu_pipeline_release(const GpuDevice * gpu, SDL_GPUGraphicsPipeline ** pipeline) {
    if (!pipeline || !*pipeline) return;
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (device) SDL_ReleaseGPUGraphicsPipeline(device, *pipeline);
    *pipeline = NULL;
}

void gpu_shader_release(const GpuDevice * gpu, SDL_GPUShader ** shader) {
    if (!shader || !*shader) return;
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (device) SDL_ReleaseGPUShader(device, *shader);
    *shader = NULL;
}
