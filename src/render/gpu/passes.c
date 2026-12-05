//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include "render/gpu/passes.h"

#include <SDL3/SDL.h>

#include "render/gpu/passes/sprite_pass.h"
#include "render/gpu/passes/world_pass.h"

static GpuDevice * gpu = NULL;

bool passes_init(GpuDevice * gpu_device, const int scene_width, const PassTargetFormats * scene_targets, GpuUploader * uploader) {
    if (!gpu_device || !scene_targets || !uploader) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot initialize pipeline without a GPU device or scene targets");
        return false;
    }

    if (gpu) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Render passes are already initialized");
        return false;
    }

    gpu = gpu_device;
    if (!world_pass_init(gpu, scene_width, scene_targets, uploader) || !sprite_pass_init(gpu, scene_targets)) {
        passes_teardown();
        return false;
    }

    return true;
}

void passes_teardown(void) {
    if (!gpu) return;

    sprite_pass_teardown(gpu);
    world_pass_teardown(gpu);
    gpu = NULL;
}
