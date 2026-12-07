//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_SCENE_H
#define BULLETCASTER_SCENE_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"
#include "render/gpu/passes.h"
#include "render/frame_view.h"

bool scene_init(GpuDevice * gpu, int width, int height);
void scene_teardown(void);

// depth_view draws grayscale depth instead of color (F4)
bool scene_render(const FrameView *view, bool depth_view);

SDL_GPUTexture *scene_get_color_texture(void);
// bytes the last frame uploaded, for the metrics overlay
Uint32 scene_get_upload_bytes(void);
// formats of the scene color and depth targets, for the passes that draw into them
PassTargetFormats scene_get_target_formats(void);

#endif //BULLETCASTER_SCENE_H
