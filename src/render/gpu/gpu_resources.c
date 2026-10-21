//
// Created by Kyrylo Pylinskyi on 21/10/2026.
//

#include "render/gpu/gpu_resources.h"

void gpu_texture_release(const GpuDevice * gpu, SDL_GPUTexture ** texture) {
    if (!texture || !*texture) return;
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (device) SDL_ReleaseGPUTexture(device, *texture);
    *texture = NULL;
}

void gpu_buffer_release(const GpuDevice * gpu, SDL_GPUBuffer ** buffer) {
    if (!buffer || !*buffer) return;
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (device) SDL_ReleaseGPUBuffer(device, *buffer);
    *buffer = NULL;
}

void gpu_transfer_buffer_release(const GpuDevice * gpu, SDL_GPUTransferBuffer ** transfer) {
    if (!transfer || !*transfer) return;
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (device) SDL_ReleaseGPUTransferBuffer(device, *transfer);
    *transfer = NULL;
}

void gpu_pipeline_release(const GpuDevice * gpu, SDL_GPUGraphicsPipeline ** pipeline) {
    if (!pipeline || !*pipeline) return;
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (device) SDL_ReleaseGPUGraphicsPipeline(device, *pipeline);
    *pipeline = NULL;
}

void gpu_shader_release(const GpuDevice * gpu, SDL_GPUShader ** shader) {
    if (!shader || !*shader) return;
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (device) SDL_ReleaseGPUShader(device, *shader);
    *shader = NULL;
}
