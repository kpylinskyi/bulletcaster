//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_SPRITE_PASS_H
#define BULLETCASTER_SPRITE_PASS_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"
#include "render/gpu/gpu_upload.h"
#include "render/gpu/passes.h"

bool sprite_pass_init(const GpuDevice * gpu, const PassTargetFormats * targets);
void sprite_pass_teardown(const GpuDevice * gpu);
bool sprite_pass_prepare(GpuUploader * uploader, Uint32 * instance_count);
void sprite_pass_record(SDL_GPURenderPass *pass, Uint32 instance_count);

#endif //BULLETCASTER_SPRITE_PASS_H
