//
// Created by Kyrylo Pylinskyi on 24/09/2026.
//

#ifndef BULLETCASTER_TEXTURE_H
#define BULLETCASTER_TEXTURE_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"
#include "render/gpu/gpu_upload.h"
#include "world/sprite.h"

// sprites are packed into layers of this size, smaller ones use the top-left corner
#define SPRITE_TEXTURE_MAX_WIDTH  64
#define SPRITE_TEXTURE_MAX_HEIGHT 64

// loads tile and sprite arrays and stages them into uploader; the copy runs when the caller flushes
bool texture_init(GpuDevice *gpu, GpuUploader *uploader);
void texture_teardown(void);

int texture_get_sprite_width(SpriteTextureId id);
int texture_get_sprite_height(SpriteTextureId id);

// 2D array textures, one layer per TileTextureId / SpriteTextureId
SDL_GPUTexture *texture_get_tiles(void);
SDL_GPUTexture *texture_get_sprites(void);

#endif //BULLETCASTER_TEXTURE_H
