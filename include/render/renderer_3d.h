//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#ifndef BULLETCASTER_RENDERER_3D_H
#define BULLETCASTER_RENDERER_3D_H

#include <stdbool.h>

#include "render/frame_view.h"

// requires video_init; renders on the GPU, or on the CPU when video has no GPU device
bool renderer_3d_init(void);
void renderer_3d_teardown(void);

bool renderer_3d_render(const FrameView *view);

// draws the scene as grayscale depth instead of color
void renderer_3d_set_depth_view(bool enabled);
bool renderer_3d_get_depth_view(void);

// bytes the last frame uploaded to the GPU; 0 on the CPU fallback
unsigned int renderer_3d_get_upload_bytes(void);

#endif //BULLETCASTER_RENDERER_3D_H
