//
// Created by Kyrylo Pylinskyi on 24/09/2026.
//

#ifndef BULLETCASTER_TEXTURE_H
#define BULLETCASTER_TEXTURE_H

#include <stdbool.h>

#include "world/sprite.h"
#include "world/tile.h"

// sprites are packed into layers of this size, smaller ones use the top-left corner
#define SPRITE_TEXTURE_MAX_WIDTH  64
#define SPRITE_TEXTURE_MAX_HEIGHT 64

// requires video_init: textures are uploaded to the GPU when there is one
bool texture_init(void);
void texture_teardown(void);

int texture_get_sprite_width(SpriteTextureId id);
int texture_get_sprite_height(SpriteTextureId id);

#endif //BULLETCASTER_TEXTURE_H
