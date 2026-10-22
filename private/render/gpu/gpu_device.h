//
// Created by Kyrylo Pylinskyi on 21/10/2026.
//

#ifndef BULLETCASTER_GPU_DEVICE_H
#define BULLETCASTER_GPU_DEVICE_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

typedef enum GpuSamplerKind {
    GPU_SAMPLER_POINT_CLAMP,    // nearest, clamp to edge: tiles, sprites, map
    GPU_SAMPLER_COUNT
} GpuSamplerKind;

typedef struct GpuDeviceDesc {
    bool debug;
    const char * shader_dir;
} GpuDeviceDesc;

typedef struct GpuDevice GpuDevice;

GpuDevice * gpu_device_create(const GpuDeviceDesc * desc); // desc may be NULL: defaults to debug and "shaders" next to the executable
void gpu_device_destroy(GpuDevice * gpu); // NULL-safe; waits for the GPU to go idle before destroying
void gpu_device_wait_idle(const GpuDevice * gpu);

SDL_GPUDevice * gpu_device_handle(const GpuDevice * gpu);
SDL_GPUShaderFormat gpu_device_shader_format(const GpuDevice * gpu);
SDL_GPUTextureFormat gpu_device_depth_format(const GpuDevice * gpu);
SDL_GPUSampler * gpu_device_sampler(const GpuDevice * gpu, GpuSamplerKind kind);
const char * gpu_device_shader_extension(const GpuDevice * gpu);
const char * gpu_device_shader_entrypoint(const GpuDevice * gpu);
const char * gpu_device_shader_dir(const GpuDevice * gpu);

#endif //BULLETCASTER_GPU_DEVICE_H
