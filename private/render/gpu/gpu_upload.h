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

#define GPU_UPLOAD_ALIGNMENT  16u   // allocation boundary
#define GPU_UPLOAD_MAX_COPIES 64    // pending copies per batch

typedef struct GpuUploaderDesc {
    Uint32 capacity;                // bytes
    const char * debug_name;        // may be NULL
} GpuUploaderDesc;

typedef struct GpuUploader GpuUploader;

GpuUploader * gpu_uploader_create(const GpuDevice * gpu, const GpuUploaderDesc * desc);
void gpu_uploader_destroy(GpuUploader * uploader);  // NULL-safe

/*
 * begin -> alloc -> flush. alloc returns NULL when full; its pointer is valid until flush.
 * flush records one copy pass outside render passes and never submits.
 */

bool gpu_uploader_begin(GpuUploader * uploader);
void * gpu_uploader_alloc_buffer(GpuUploader * uploader, SDL_GPUBuffer * buffer, Uint32 dst_offset, Uint32 size, bool cycle);
bool gpu_uploader_flush(GpuUploader * uploader, SDL_GPUCommandBuffer * cmd);

Uint32 gpu_uploader_bytes_used(const GpuUploader * uploader);   // peak since create

#endif //BULLETCASTER_GPU_UPLOAD_H
