//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_UPLOAD_H
#define BULLETCASTER_UPLOAD_H

#include <SDL3/SDL_gpu.h>

void *gpu_map_transfer_buffer(SDL_GPUDevice *device, SDL_GPUTransferBuffer *transfer, bool cycle);
void gpu_unmap_transfer_buffer(SDL_GPUDevice *device, SDL_GPUTransferBuffer *transfer);

SDL_GPUCopyPass *gpu_begin_copy_pass(SDL_GPUCommandBuffer *cmd);
void gpu_end_copy_pass(SDL_GPUCopyPass *copy);

bool gpu_upload_buffer(SDL_GPUCommandBuffer *cmd, SDL_GPUTransferBuffer *transfer, SDL_GPUBuffer *buffer, Uint32 size);

#endif //BULLETCASTER_UPLOAD_H
