//
// Created by Kyrylo Pylinskyi on 27/08/2026.
//

#ifndef BULLETCASTER_MAP_H
#define BULLETCASTER_MAP_H

#define MAP_H 24
#define MAP_W 24

#include <stdbool.h>

enum Map {
    FLOOR = 0,
    WALL1 = 1,
    WALL2 = 2,
    WALL3 = 3,
    WALL4 = 4,
    WALL5 = 5,
};

bool map_init(void);

int map_get(int x, int y);

#endif //BULLETCASTER_MAP_H
