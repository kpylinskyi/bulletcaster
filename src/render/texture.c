//
// Created by Kyrylo Pylinskyi on 24/09/2026.
//

#include "render/texture.h"

#include <string.h>
#include <stdlib.h>

#include <SDL3/SDL.h>

#include "SDL3_image/SDL_image.h"
#include "world/sprite.h"
#include "world/tile.h"

// magenta color represents missing texture
#define TEXTURE_MISSING_COLOR 0xFF00CDFFu

// check textures size is power of two
_Static_assert((TILE_TEXTURE_WIDTH & (TILE_TEXTURE_WIDTH - 1)) == 0, "Tile width must be power of two");
_Static_assert((TILE_TEXTURE_HEIGHT & (TILE_TEXTURE_HEIGHT - 1)) == 0, "Tile height must be power of two");

static Texture tile_textures[TILE_COUNT] = {0};
static Texture sprite_textures[SPRITE_COUNT] = {0};

static bool load_texture(const char *path, Texture *texture, const int expected_width, const int expected_height) {
    if (!path) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Texture asset path is missing");
        return false;
    }

    SDL_Surface *surface = IMG_Load(path);
    if (!surface) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,"Failed to load texture '%s': %s\n", path, SDL_GetError());
        return false;
    }

    SDL_Surface *converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA8888);
    SDL_DestroySurface(surface);
    if (!converted) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,"Failed to convert '%s': %s\n", path, SDL_GetError());
        return false;
    }

    if ((expected_width > 0 && converted->w != expected_width) ||
        (expected_height > 0 && converted->h != expected_height)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "'%s' is %dx%d, expected %dx%d\n",
                path, converted->w, converted->h, expected_width, expected_height);
        SDL_DestroySurface(converted);
        return false;
    }

    const size_t width = (size_t) converted->w;
    const size_t height = (size_t) converted->h;
    if (width > SIZE_MAX / height / sizeof(*texture->pixels)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Texture '%s' is too large", path);
        SDL_DestroySurface(converted);
        return false;
    }

    uint32_t *pixels = malloc(width * height * sizeof(*pixels));
    if (!pixels) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Allocation failed for '%s'", path);
        SDL_DestroySurface(converted);
        return false;
    }

    const uint8_t *source = (const uint8_t *) converted->pixels;
    for (int row = 0; row < converted->h; ++row) {
        memcpy(&pixels[(size_t) row * width],
            source + (size_t) row * (size_t) converted->pitch,
            width * sizeof(*pixels));
    }

    SDL_DestroySurface(converted);
    *texture = (Texture) {
        .pixels = pixels,
        .width = (int) width,
        .height = (int) height
    };

    return true;
}

static bool load_tile(const TileTextureId id) {
    if ((int) id <= TILE_NONE || (int) id >= TILE_COUNT) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Invalid tile texture ID %d", (int) id);
        return false;
    }

    return load_texture(tile_asset_path(id), &tile_textures[id], TILE_TEXTURE_WIDTH,TILE_TEXTURE_HEIGHT);
}

static bool load_sprite(const SpriteTextureId id) {
    if ((int) id <= SPRITE_NONE || (int) id >= SPRITE_COUNT) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Invalid sprite texture ID %d", (int) id);
        return false;
    }

    return load_texture(sprite_asset_path(id), &sprite_textures[id], 0, 0);
}

bool texture_init(void) {
    for (int id = TILE_NONE + 1; id < TILE_COUNT; ++id) {
        if (!load_tile( (TileTextureId) id )) {
            texture_teardown();
            return false;
        }
    }

    for (int id = SPRITE_NONE + 1; id < SPRITE_COUNT; ++id) {
        if (!load_sprite((SpriteTextureId) id)) {
            texture_teardown();
            return false;
        }
    }

    SDL_Log("Loaded %d tile textures and %d sprite textures", TILE_COUNT - 1, SPRITE_COUNT - 1);
    return true;
}

void texture_teardown(void) {
    for (int i = 0; i < TILE_COUNT; ++i) {
        free(tile_textures[i].pixels);
        tile_textures[i] = (Texture) {0};
    }

    for (int i = 0; i < SPRITE_COUNT; ++i) {
        free(sprite_textures[i].pixels);
        sprite_textures[i] = (Texture) {0};
    }
}

uint32_t texture_get_tile(const TileTextureId id, const int x, const int y) {
    if ((int) id <= TILE_NONE || (int) id >= TILE_COUNT || !tile_textures[id].pixels) {
        return TEXTURE_MISSING_COLOR;
    }

    const int tx = x & ( TILE_TEXTURE_WIDTH - 1 );
    const int ty = y & ( TILE_TEXTURE_HEIGHT - 1 );

    return tile_textures[id].pixels[TILE_TEXTURE_WIDTH * ty + tx];
}

uint32_t texture_get_sprite(const SpriteTextureId id, const int x, const int y) {
    if ((int) id <= SPRITE_NONE || (int) id >= SPRITE_COUNT || !sprite_textures[id].pixels) {
        return TEXTURE_MISSING_COLOR;
    }

    const Texture *texture = &sprite_textures[id];
    if (x < 0 || x >= texture->width || y < 0 || y >= texture->height) {
        return TEXTURE_MISSING_COLOR;
    }

    return texture->pixels[(size_t) y * (size_t) texture->width + (size_t) x];
}

int texture_get_sprite_width(const SpriteTextureId id) {
    if ((int) id <= SPRITE_NONE || (int) id >= SPRITE_COUNT) {
        return 0;
    }

    return sprite_textures[id].width;
}

int texture_get_sprite_height(const SpriteTextureId id) {
    if ((int) id <= SPRITE_NONE || (int) id >= SPRITE_COUNT) {
        return 0;
    }

    return sprite_textures[id].height;
}