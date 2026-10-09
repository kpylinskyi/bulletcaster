//
// Created by Kyrylo Pylinskyi on 24/09/2026.
//

#include "texture.h"

#include <string.h>
#include <stdlib.h>

#include <SDL3/SDL.h>

#include "mathutil.h"
#include "SDL3_image/SDL_image.h"

// magenta color represents missing texture
#define TEXTURE_MISSING_COLOR 0xFF00CDFFu

// check textures size is power of two
_Static_assert((TILE_TEXTURE_WIDTH & (TILE_TEXTURE_WIDTH - 1)) == 0, "Tile width must be power of two");
_Static_assert((TILE_TEXTURE_HEIGHT & (TILE_TEXTURE_HEIGHT - 1)) == 0, "Tile height must be power of two");

#define TILE_PATH_ENTRY(name, file) [name] = "assets/LAB/wall/" file ".png",
#define TILE_NAME_ENTRY(name, file) [name] = #name,

static const char *const tile_paths[TILE_COUNT] = {
    TILE_LIST(TILE_PATH_ENTRY)
};

static const char *const tile_names[TILE_COUNT] = {
    [TILE_NONE] = "TILE_NONE",
    TILE_LIST(TILE_NAME_ENTRY)
};

#undef TILE_PATH_ENTRY
#undef TILE_NAME_ENTRY

static uint32_t *tile_pixels[TILE_COUNT] = {NULL};

static bool load_tile(const TileTextureId id) {
    const char *path = tile_paths[id];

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

    if (converted->w != TILE_TEXTURE_WIDTH || converted->h != TILE_TEXTURE_HEIGHT) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "'%s' is %dx%d, expected %dx%d\n",
                path, converted->w, converted->h, TILE_TEXTURE_WIDTH, TILE_TEXTURE_HEIGHT);
        SDL_DestroySurface(converted);
        return false;
    }

    uint32_t *pixels = (uint32_t*) malloc(TILE_TEXTURE_WIDTH * TILE_TEXTURE_HEIGHT * sizeof(uint32_t));
    if ( !pixels ) {
        SDL_LogError( SDL_LOG_CATEGORY_APPLICATION,"Allocation failed for '%s'\n", path );
        SDL_DestroySurface(converted);
        return false;
    }

    // SDL surface may has padding between rows
    const uint8_t *source = (const uint8_t *) converted->pixels;
    for ( int row = 0; row < TILE_TEXTURE_HEIGHT; ++row ) {
        memcpy(&pixels[row * TILE_TEXTURE_WIDTH],
            source + (size_t) row * (size_t) converted->pitch,
            TILE_TEXTURE_WIDTH * sizeof(uint32_t));
    }

    SDL_DestroySurface(converted);
    tile_pixels[id] = pixels;

    return true;
}

bool texture_init(void) {
    for (int id = TILE_NONE + 1; id < TILE_COUNT; ++id) {
        if (!load_tile( (TileTextureId) id )) {
            texture_teardown();
            return false;
        }
    }

    SDL_Log("Loaded %d tile textures", TILE_COUNT - 1);
    return true;
}

void texture_teardown(void) {
    for ( int i = 0; i < TILE_COUNT; ++i ) {
        free(tile_pixels[i]);
        tile_pixels[i] = NULL;
    }
}

uint32_t texture_get_tile(const TileTextureId id, const int x, const int y) {
    if ( (int) id <= TILE_NONE || (int) id >= TILE_COUNT || !tile_pixels[id]) {
        return TEXTURE_MISSING_COLOR;
    }

    const int tx = x & ( TILE_TEXTURE_WIDTH - 1 );
    const int ty = y & ( TILE_TEXTURE_HEIGHT - 1 );

    return tile_pixels[id][TILE_TEXTURE_WIDTH * ty + tx];
}