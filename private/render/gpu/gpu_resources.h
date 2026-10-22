//
// Created by Kyrylo Pylinskyi on 21/10/2026.
//

#ifndef BULLETCASTER_GPU_RESOURCES_H
#define BULLETCASTER_GPU_RESOURCES_H

#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"

/*
 * Creation descriptors. Zero-initialised fields fall back to sane defaults;
 * debug_name is shown in capture tools such as RenderDoc or Xcode's GPU debugger.
 */

typedef struct GpuTextureDesc {
    SDL_GPUTextureType type;            // 0 = 2D
    SDL_GPUTextureFormat format;
    SDL_GPUTextureUsageFlags usage;
    Uint32 width, height;
    Uint32 layers;                      // 0 -> 1
    const char * debug_name;            // may be NULL
} GpuTextureDesc;

typedef struct GpuBufferDesc {
    SDL_GPUBufferUsageFlags usage;
    Uint32 size;
    const char * debug_name;
} GpuBufferDesc;

/*
 * Create a device resource from its descriptor and apply its debug name.
 * Returns NULL and logs the resource's name on failure; release with the matching *_release.
 */

SDL_GPUTexture * gpu_texture_create(const GpuDevice * gpu, const GpuTextureDesc * desc);
SDL_GPUBuffer * gpu_buffer_create(const GpuDevice * gpu, const GpuBufferDesc * desc);

/*
 * Label a range of commands in capture tools; NULL-safe.
 * Pushes and pops must balance within one command buffer and nest, never overlap, a render pass.
 */

void gpu_debug_group_push(SDL_GPUCommandBuffer * cmd, const char * name);
void gpu_debug_group_pop(SDL_GPUCommandBuffer * cmd);

/*
 * Release a device resource and set the caller's pointer to NULL; NULL-safe.
 * Samplers are device-owned (gpu_device_sampler) and are never released here.
 */

void gpu_texture_release(const GpuDevice * gpu, SDL_GPUTexture ** texture);
void gpu_buffer_release(const GpuDevice * gpu, SDL_GPUBuffer ** buffer);
void gpu_transfer_buffer_release(const GpuDevice * gpu, SDL_GPUTransferBuffer ** transfer);
void gpu_pipeline_release(const GpuDevice * gpu, SDL_GPUGraphicsPipeline ** pipeline);
void gpu_shader_release(const GpuDevice * gpu, SDL_GPUShader ** shader);

#endif //BULLETCASTER_GPU_RESOURCES_H
