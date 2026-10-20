#include "render/gpu/gpu.h"

#include <SDL3/SDL.h>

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

SDL_GPUCopyPass *gpu_begin_copy_pass(SDL_GPUCommandBuffer *cmd) {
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

void gpu_end_copy_pass(SDL_GPUCopyPass *copy) {
    if (!copy) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot end a missing GPU copy pass");
        return;
    }
    SDL_EndGPUCopyPass(copy);
}

bool gpu_upload_buffer(SDL_GPUCommandBuffer *cmd, SDL_GPUTransferBuffer *transfer, SDL_GPUBuffer *buffer, const Uint32 size) {
    if (!cmd || !transfer || !buffer || size == 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot upload a GPU buffer with invalid arguments");
        return false;
    }

    SDL_GPUCopyPass *copy = gpu_begin_copy_pass(cmd);
    if (!copy) return false;

    SDL_UploadToGPUBuffer(copy,
        &(SDL_GPUTransferBufferLocation) { .transfer_buffer = transfer },
        &(SDL_GPUBufferRegion) { .buffer = buffer, .size = size },
        true);
    gpu_end_copy_pass(copy);
    return true;
}
