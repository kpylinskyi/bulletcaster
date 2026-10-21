//
// Created by Kyrylo Pylinskyi on 21/10/2026.
//

#ifndef BULLETCASTER_GPU_RESOURCES_H
#define BULLETCASTER_GPU_RESOURCES_H

#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"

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
