//
// Created by Kyrylo Pylinskyi on 24/09/2026.
//

#ifndef BULLETCASTER_TEXTURE_H
#define BULLETCASTER_TEXTURE_H

#include <stdbool.h>
#include <stdint.h>

#define WALL_TEXTURE_COUNT 8
#define TEXTURE_WIDTH 64
#define TEXTURE_HEIGHT 64

bool texture_init(void);
void texture_teardown(void);
uint32_t texture_get_wall(int id, int x, int y);

#endif //BULLETCASTER_TEXTURE_H
