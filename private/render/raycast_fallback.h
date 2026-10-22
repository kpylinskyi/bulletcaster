#ifndef BULLETCASTER_RAYCAST_FALLBACK_H
#define BULLETCASTER_RAYCAST_FALLBACK_H

#include <stdbool.h>

#include "render/frame_view.h"

// software fallback for renderer_3d when there is no GPU device;
// draws into its own framebuffer and streams it into the video scene texture
bool raycast_fallback_init(int width, int height);
void raycast_fallback_teardown(void);

// depth_view draws grayscale depth instead of color (F4)
bool raycast_fallback_render(const FrameView *view, bool depth_view);

#endif //BULLETCASTER_RAYCAST_FALLBACK_H
