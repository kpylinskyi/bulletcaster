//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#ifndef BULLETCASTER_RAYCAST_H
#define BULLETCASTER_RAYCAST_H

#include <stdbool.h>

// requires video_init and texture_init
bool raycast_init(void);
void raycast_teardown(void);

void raycast_render(void);

// draws the scene as grayscale depth instead of color
void raycast_set_depth_view(bool enabled);
bool raycast_get_depth_view(void);

#endif //BULLETCASTER_RAYCAST_H
