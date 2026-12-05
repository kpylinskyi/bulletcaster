//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_WORLD_PASS_H
#define BULLETCASTER_WORLD_PASS_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"
#include "render/gpu/gpu_upload.h"
#include "render/gpu/passes.h"

// column_count: width of the scene, one wall ray per column; the map is staged into uploader
bool world_pass_init(const GpuDevice * gpu, int column_count, const PassTargetFormats * targets, GpuUploader * uploader);
void world_pass_teardown(const GpuDevice *gpu);

// casts the wall rays into the column texture in a render pass of its own;
// must run before world_pass_record, outside the scene render pass
bool world_pass_record_columns(SDL_GPUCommandBuffer *cmd);
void world_pass_record(SDL_GPURenderPass *pass);

#endif //BULLETCASTER_WORLD_PASS_H
