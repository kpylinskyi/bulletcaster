//
// Created by Kyrylo Pylinskyi on 27/08/2026.
//

#ifndef BULLETCASTER_WORLD_H
#define BULLETCASTER_WORLD_H

#define MAP_H 36
#define MAP_W 36

#include "sprite.h"

int world_get_map(int x, int y);

Sprite world_get_sprite(int index);
int world_get_sprites_count(void);

#endif //BULLETCASTER_WORLD_H
