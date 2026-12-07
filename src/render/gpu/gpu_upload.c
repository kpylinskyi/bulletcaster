//
// Created by Kyrylo Pylinskyi on 05/12/2026.
//

#include "render/gpu/gpu_upload.h"

#include <SDL3/SDL.h>

#include "render/gpu/gpu_resources.h"

typedef enum GpuUploadKind {
    GPU_UPLOAD_BUFFER,
    GPU_UPLOAD_TEXTURE
} GpuUploadKind;

// one recorded copy; kind says which union member is valid
typedef struct GpuUploadCopy {
    GpuUploadKind kind;
    Uint32 src_offset;              // into the transfer buffer
    union {
        struct {
            SDL_GPUBuffer * dst;
            Uint32 dst_offset;
            Uint32 size;
            bool cycle;
        } buffer;
        struct {
            SDL_GPUTexture * dst;
            Uint32 first_layer;
            Uint32 layer_count;
            Uint32 width, height;
            Uint32 layer_size;      // bytes; layer i starts at src_offset + i * layer_size
        } texture;
    };
} GpuUploadCopy;

struct GpuUploader {
    const GpuDevice * gpu;
    SDL_GPUTransferBuffer * transfer;
    Uint8 * mapped;                 // NULL outside begin/flush
    Uint32 capacity;
    Uint32 offset;                  // end of the last allocation
    Uint32 high_water;
    Uint32 last_batch;              // bytes the last flush uploaded
    GpuUploadCopy copies[GPU_UPLOAD_MAX_COPIES];
    int copy_count;
};

// gingerBill: align must be a power of two
static Uint32 align_forward(const Uint32 value, const Uint32 align) {
    return (value + (align - 1u)) & ~(align - 1u);
}

// reserve size bytes at an aligned offset and one copy slot; logs and returns false when full
static bool reserve(GpuUploader * uploader, const Uint32 size, const Uint32 align, Uint32 * start) {
    const Uint32 aligned = align_forward(uploader->offset, align);
    if (aligned > uploader->capacity || size > uploader->capacity - aligned) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU uploader: full, %u bytes requested, %u of %u used",
            size, uploader->offset, uploader->capacity);
        return false;
    }
    if (uploader->copy_count >= GPU_UPLOAD_MAX_COPIES) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU uploader: more than %d pending copies", GPU_UPLOAD_MAX_COPIES);
        return false;
    }

    *start = aligned;
    uploader->offset = aligned + size;
    if (uploader->offset > uploader->high_water) {
        uploader->high_water = uploader->offset;
    }
    return true;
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
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU uploader: buffer alloc outside begin/flush or with invalid arguments");
        return NULL;
    }

    Uint32 start;
    if (!reserve(uploader, size, GPU_UPLOAD_ALIGNMENT, &start)) return NULL;

    uploader->copies[uploader->copy_count++] = (GpuUploadCopy) {
        .kind = GPU_UPLOAD_BUFFER,
        .src_offset = start,
        .buffer = { .dst = buffer, .dst_offset = dst_offset, .size = size, .cycle = cycle }
    };
    return uploader->mapped + start;
}

void * gpu_uploader_alloc_texture(GpuUploader * uploader, const GpuUploadTextureRegion * region) {
    if (!uploader || !uploader->mapped || !region || !region->texture ||
        region->width == 0 || region->height == 0 || region->bytes_per_texel == 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU uploader: texture alloc outside begin/flush or with invalid arguments");
        return NULL;
    }

    const Uint32 layers = region->layer_count ? region->layer_count : 1u;

    // Uint64 so a bad region can't wrap around
    const Uint64 layer_size = (Uint64) region->width * region->height * region->bytes_per_texel;
    const Uint64 size = layer_size * layers;
    if (size > uploader->capacity) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU uploader: texture region of %llu bytes exceeds capacity %u",
            (unsigned long long) size, uploader->capacity);
        return NULL;
    }

    Uint32 start;
    if (!reserve(uploader, (Uint32) size, GPU_UPLOAD_TEXTURE_ALIGNMENT, &start)) return NULL;

    // one entry for all layers; flush expands it into one copy per layer
    uploader->copies[uploader->copy_count++] = (GpuUploadCopy) {
        .kind = GPU_UPLOAD_TEXTURE,
        .src_offset = start,
        .texture = {
            .dst = region->texture,
            .first_layer = region->first_layer,
            .layer_count = layers,
            .width = region->width,
            .height = region->height,
            .layer_size = (Uint32) layer_size
        }
    };
    return uploader->mapped + start;
}

static void record_copy(SDL_GPUCopyPass * pass, SDL_GPUTransferBuffer * transfer, const GpuUploadCopy * copy) {
    switch (copy->kind) {
    case GPU_UPLOAD_BUFFER:
        SDL_UploadToGPUBuffer(pass,
            &(SDL_GPUTransferBufferLocation) { .transfer_buffer = transfer, .offset = copy->src_offset },
            &(SDL_GPUBufferRegion) {
                .buffer = copy->buffer.dst,
                .offset = copy->buffer.dst_offset,
                .size = copy->buffer.size
            },
            copy->buffer.cycle);
        break;

    case GPU_UPLOAD_TEXTURE:
        for (Uint32 layer = 0; layer < copy->texture.layer_count; ++layer) {
            SDL_UploadToGPUTexture(pass,
                &(SDL_GPUTextureTransferInfo) {
                    .transfer_buffer = transfer,
                    .offset = copy->src_offset + layer * copy->texture.layer_size,
                    .pixels_per_row = copy->texture.width,      // tightly packed rows
                    .rows_per_layer = copy->texture.height
                },
                &(SDL_GPUTextureRegion) {
                    .texture = copy->texture.dst,
                    .layer = copy->texture.first_layer + layer,
                    .w = copy->texture.width,
                    .h = copy->texture.height,
                    .d = 1
                },
                false);     // written once at load, never in use by an earlier frame
        }
        break;
    }
}

bool gpu_uploader_flush(GpuUploader * uploader, SDL_GPUCommandBuffer * cmd) {
    if (!uploader || !cmd) return false;
    if (!uploader->mapped) return true;     // nothing begun

    // the GPU can only read the transfer buffer once it is unmapped
    SDL_UnmapGPUTransferBuffer(gpu_device_handle(uploader->gpu), uploader->transfer);
    uploader->mapped = NULL;

    const int copy_count = uploader->copy_count;
    uploader->last_batch = uploader->offset;
    uploader->copy_count = 0;
    uploader->offset = 0;
    if (copy_count == 0) return true;       // no empty copy pass

    SDL_GPUCopyPass * pass = SDL_BeginGPUCopyPass(cmd);
    if (!pass) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GPU uploader: failed to begin copy pass: %s", SDL_GetError());
        return false;
    }

    for (int i = 0; i < copy_count; ++i) {
        record_copy(pass, uploader->transfer, &uploader->copies[i]);
    }

    SDL_EndGPUCopyPass(pass);
    return true;
}

Uint32 gpu_uploader_bytes_used(const GpuUploader * uploader) {
    return uploader ? uploader->high_water : 0;
}

Uint32 gpu_uploader_last_batch_bytes(const GpuUploader * uploader) {
    return uploader ? uploader->last_batch : 0;
}
