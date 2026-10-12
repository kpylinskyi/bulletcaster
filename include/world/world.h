//
// Created by Kyrylo Pylinskyi on 27/08/2026.
//

#ifndef BULLETCASTER_MAP_H
#define BULLETCASTER_MAP_H

#define MAP_H 36
#define MAP_W 36

#include "sprite.h"

int world_get_map(int x, int y);

Sprite world_get_sprite(int index);
int world_get_sprites_count(void);

#endif //BULLETCASTER_MAP_H
