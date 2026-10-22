#ifndef BULLETCASTER_RAYCAST_FALLBACK_H
#define BULLETCASTER_RAYCAST_FALLBACK_H

#include <stdbool.h>

#include "world/tile.h"

// software fallback for render/raycast.c when there is no GPU device;
// draws into video_internal_get_scene_pixels()
bool raycast_fallback_init(void);
void raycast_fallback_teardown(void);

void raycast_fallback_render(TileTextureId ceiling_tile, TileTextureId floor_tile, bool depth_view);

#endif //BULLETCASTER_RAYCAST_FALLBACK_H
