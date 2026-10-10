//
// Created by Kyrylo Pylinskyi on 24/09/2026.
//

#ifndef BULLETCASTER_TEXTURE_H
#define BULLETCASTER_TEXTURE_H

#include <stdbool.h>
#include <stdint.h>

#include "world/sprite.h"
#include "world/tile.h"

typedef struct {
    uint32_t *pixels;
    int width;
    int height;
} Texture;

bool texture_init(void);
void texture_teardown(void);
uint32_t texture_get_tile(TileTextureId id, int x, int y);
uint32_t texture_get_sprite(SpriteTextureId id, int x, int y);
int texture_get_sprite_width(SpriteTextureId id);
int texture_get_sprite_height(SpriteTextureId id);

#endif //BULLETCASTER_TEXTURE_H
