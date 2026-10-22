#ifndef BULLETCASTER_TEXTURE_INTERNAL_H
#define BULLETCASTER_TEXTURE_INTERNAL_H

#include <SDL3/SDL_gpu.h>

// 2D array textures, one layer per TileTextureId / SpriteTextureId
SDL_GPUTexture *texture_internal_get_tiles(void);
SDL_GPUTexture *texture_internal_get_sprites(void);

// the same layers in memory for the CPU renderer, RGBA32, one layer after another:
// tiles are TILE_TEXTURE_WIDTH x TILE_TEXTURE_HEIGHT,
// sprites SPRITE_TEXTURE_MAX_WIDTH x SPRITE_TEXTURE_MAX_HEIGHT
const Uint32 *texture_internal_get_tile_pixels(void);
const Uint32 *texture_internal_get_sprite_pixels(void);

#endif //BULLETCASTER_TEXTURE_INTERNAL_H
