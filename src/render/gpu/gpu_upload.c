//
// Created by Kyrylo Pylinskyi on 05/12/2026.
//

#include "render/gpu/gpu_upload.h"

#include <SDL3/SDL.h>

#include "render/gpu/gpu_resources.h"

typedef struct GpuUploadCopy {
    Uint32 src_offset;              // into the transfer buffer
    SDL_GPUBuffer * dst;
    Uint32 dst_offset;
    Uint32 size;
    bool cycle;
} GpuUploadCopy;

struct GpuUploader {
    const GpuDevice * gpu;
    SDL_GPUTransferBuffer * transfer;
    Uint8 * mapped;                 // NULL outside begin/flush
    Uint32 capacity;
    Uint32 offset;                  // end of the last allocation
    Uint32 high_water;
    GpuUploadCopy copies[GPU_UPLOAD_MAX_COPIES];
    int copy_count;
};

// gingerBill: align must be a power of two
static Uint32 align_forward(const Uint32 value, const Uint32 align) {
    return (value + (align - 1u)) & ~(align - 1u);
}

GpuUploader * gpu_uploader_create(const GpuDevice * gpu, const GpuUploaderDesc * desc) {
    if (!gpu || !desc || desc->capacity == 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot create a GPU uploader without a device and a capacity");
        return NULL;
    }

    GpuUploader * uploader = SDL_calloc(1, sizeof(GpuUploader));
    if (!uploader) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to allocate GPU uploader: %s", SDL_GetError());
        return NULL;
    }

    SDL_GPUTransferBuffer * transfer = SDL_CreateGPUTransferBuffer(gpu_device_handle(gpu),
        &(SDL_GPUTransferBufferCreateInfo) {
            .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
            .size = desc->capacity
        });
    if (!transfer) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create GPU upload transfer buffer: %s", SDL_GetError());
        SDL_free(uploader);
        return NULL;
    }

    uploader->gpu = gpu;
    uploader->transfer = transfer;
    uploader->capacity = desc->capacity;
    return uploader;
}

void gpu_uploader_destroy(GpuUploader * uploader) {
    if (!uploader) return;

    if (uploader->mapped) {
        SDL_UnmapGPUTransferBuffer(gpu_device_handle(uploader->gpu), uploader->transfer);
    }
    gpu_transfer_buffer_release(uploader->gpu, &uploader->transfer);
    SDL_free(uploader);
}

bool gpu_uploader_begin(GpuUploader * uploader) {
    if (!uploader) return false;
    if (uploader->mapped) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU uploader: begin without flush");
        return false;
    }

    uploader->mapped = SDL_MapGPUTransferBuffer(gpu_device_handle(uploader->gpu), uploader->transfer, true);
    if (!uploader->mapped) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU uploader: failed to map transfer buffer: %s", SDL_GetError());
        return false;
    }

    uploader->offset = 0;
    uploader->copy_count = 0;
    return true;
}

void * gpu_uploader_alloc_buffer(GpuUploader * uploader, SDL_GPUBuffer * buffer, const Uint32 dst_offset, const Uint32 size, const bool cycle) {
    if (!uploader || !uploader->mapped || !buffer || size == 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU uploader: alloc outside begin/flush or with invalid arguments");
        return NULL;
    }

    const Uint32 start = align_forward(uploader->offset, GPU_UPLOAD_ALIGNMENT);
    if (start > uploader->capacity || size > uploader->capacity - start) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU uploader: full, %u bytes requested, %u of %u used",
            size, uploader->offset, uploader->capacity);
        return NULL;
    }
    if (uploader->copy_count >= GPU_UPLOAD_MAX_COPIES) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU uploader: more than %d pending copies", GPU_UPLOAD_MAX_COPIES);
        return NULL;
    }

    uploader->copies[uploader->copy_count++] = (GpuUploadCopy) {
        .src_offset = start,
        .dst = buffer,
        .dst_offset = dst_offset,
        .size = size,
        .cycle = cycle
    };

    uploader->offset = start + size;
    if (uploader->offset > uploader->high_water) {
        uploader->high_water = uploader->offset;
    }
    return uploader->mapped + start;
}

bool gpu_uploader_flush(GpuUploader * uploader, SDL_GPUCommandBuffer * cmd) {
    if (!uploader || !cmd) return false;
    if (!uploader->mapped) return true;     // nothing begun

    // the GPU can only read the transfer buffer once it is unmapped
    SDL_UnmapGPUTransferBuffer(gpu_device_handle(uploader->gpu), uploader->transfer);
    uploader->mapped = NULL;

    const int copy_count = uploader->copy_count;
    uploader->copy_count = 0;
    uploader->offset = 0;
    if (copy_count == 0) return true;       // no empty copy pass

    SDL_GPUCopyPass * pass = SDL_BeginGPUCopyPass(cmd);
    if (!pass) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU uploader: failed to begin copy pass: %s", SDL_GetError());
        return false;
    }

    for (int i = 0; i < copy_count; ++i) {
        const GpuUploadCopy * copy = &uploader->copies[i];
        SDL_UploadToGPUBuffer(pass,
            &(SDL_GPUTransferBufferLocation) { .transfer_buffer = uploader->transfer, .offset = copy->src_offset },
            &(SDL_GPUBufferRegion) { .buffer = copy->dst, .offset = copy->dst_offset, .size = copy->size },
            copy->cycle);
    }

    SDL_EndGPUCopyPass(pass);
    return true;
}

Uint32 gpu_uploader_bytes_used(const GpuUploader * uploader) {
    return uploader ? uploader->high_water : 0;
}
