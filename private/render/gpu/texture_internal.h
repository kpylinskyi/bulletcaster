#ifndef BULLETCASTER_TEXTURE_INTERNAL_H
#define BULLETCASTER_TEXTURE_INTERNAL_H

#include <SDL3/SDL_gpu.h>

// 2D array textures, one layer per TileTextureId / SpriteTextureId
SDL_GPUTexture *texture_internal_get_tiles(void);
SDL_GPUTexture *texture_internal_get_sprites(void);

#endif //BULLETCASTER_TEXTURE_INTERNAL_H
