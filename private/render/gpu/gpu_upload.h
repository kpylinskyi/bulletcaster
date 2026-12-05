//
// Created by Kyrylo Pylinskyi on 05/12/2026.
//

#ifndef BULLETCASTER_GPU_UPLOAD_H
#define BULLETCASTER_GPU_UPLOAD_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"

/*
 * Linear allocator over one transfer buffer, mapped with cycle; caller sizes it.
 */

#define GPU_UPLOAD_ALIGNMENT         16u    // buffer allocation boundary
#define GPU_UPLOAD_TEXTURE_ALIGNMENT 512u   // D3D12 texture copy placement
#define GPU_UPLOAD_MAX_COPIES        64     // pending copies per batch; a texture alloc is one

typedef struct GpuUploaderDesc {
    Uint32 capacity;                // bytes
    const char * debug_name;        // may be NULL
} GpuUploaderDesc;

typedef struct GpuUploader GpuUploader;

typedef struct GpuUploadTextureRegion {
    SDL_GPUTexture * texture;
    Uint32 first_layer;
    Uint32 layer_count;             // 0 -> 1
    Uint32 width, height;
    Uint32 bytes_per_texel;         // 1 for R8, 4 for RGBA8
} GpuUploadTextureRegion;

GpuUploader * gpu_uploader_create(const GpuDevice * gpu, const GpuUploaderDesc * desc);
void gpu_uploader_destroy(GpuUploader * uploader);  // NULL-safe

/*
 * begin -> alloc -> flush. alloc returns NULL when full; its pointer is valid until flush.
 * flush records one copy pass outside render passes and never submits.
 */

bool gpu_uploader_begin(GpuUploader * uploader);
void * gpu_uploader_alloc_buffer(GpuUploader * uploader, SDL_GPUBuffer * buffer, Uint32 dst_offset, Uint32 size, bool cycle);
void * gpu_uploader_alloc_texture(GpuUploader * uploader, const GpuUploadTextureRegion * region);   // layer_count layers back to back, rows tightly packed
bool gpu_uploader_flush(GpuUploader * uploader, SDL_GPUCommandBuffer * cmd);

Uint32 gpu_uploader_bytes_used(const GpuUploader * uploader);   // peak since create
Uint32 gpu_uploader_last_batch_bytes(const GpuUploader * uploader);  // bytes of the last flushed batch

#endif //BULLETCASTER_GPU_UPLOAD_H
