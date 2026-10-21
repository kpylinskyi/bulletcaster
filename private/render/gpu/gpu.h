//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_GPU_H
#define BULLETCASTER_GPU_H

#include <SDL3/SDL_gpu.h>

void *gpu_map_transfer_buffer(SDL_GPUDevice *device, SDL_GPUTransferBuffer *transfer, bool cycle);
void gpu_unmap_transfer_buffer(SDL_GPUDevice *device, SDL_GPUTransferBuffer *transfer);

SDL_GPUTexture *gpu_create_texture_2d(
    SDL_GPUDevice *device,
    Uint32 width,
    Uint32 height,
    SDL_GPUTextureFormat format,
    SDL_GPUTextureUsageFlags usage
);

SDL_GPUTextureFormat gpu_pick_depth_format(SDL_GPUDevice *device);

SDL_GPUCopyPass *gpu_begin_copy_pass(SDL_GPUCommandBuffer *cmd);
void gpu_end_copy_pass(SDL_GPUCopyPass *copy);

bool gpu_upload_buffer(
    SDL_GPUCommandBuffer *cmd,
    SDL_GPUTransferBuffer *transfer,
    SDL_GPUBuffer *buffer,
    Uint32 transfer_offset,
    Uint32 buffer_offset,
    Uint32 size,
    bool cycle
);

bool gpu_upload_texture_layers(
    SDL_GPUDevice *device,
    SDL_GPUTransferBuffer *transfer,
    SDL_GPUTexture *texture,
    Uint32 layer_size,
    Uint32 layer_count,
    Uint32 layer_width,
    Uint32 layer_height,
    bool cycle
);

#endif //BULLETCASTER_GPU_H
