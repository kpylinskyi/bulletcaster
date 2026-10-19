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

#endif //BULLETCASTER_RAYCAST_H
