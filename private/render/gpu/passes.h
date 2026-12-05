//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_PASSES_H
#define BULLETCASTER_PASSES_H

#include <stdbool.h>

#include "render/gpu/gpu_device.h"
#include "render/gpu/gpu_upload.h"

// formats of the targets a pass draws into; pipelines must match them exactly
typedef struct PassTargetFormats {
    SDL_GPUTextureFormat color;
    SDL_GPUTextureFormat depth;     // INVALID when the pass has no depth target
} PassTargetFormats;

// scene_width: one wall ray is cast per column of the scene; static pass data is staged into uploader
bool passes_init(GpuDevice * gpu, int scene_width, const PassTargetFormats * scene_targets, GpuUploader * uploader);
void passes_teardown(void);

#endif //BULLETCASTER_PASSES_H
