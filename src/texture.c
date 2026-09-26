//
// Created by Kyrylo Pylinskyi on 24/09/2026.
//

#include "texture.h"

#include <stdlib.h>
#include <SDL3/SDL.h>

#include "SDL3_image/SDL_image.h"

static uint32_t* wall_textures[WALL_TEXTURE_COUNT] = {NULL};

static const char* wall_texture_paths[WALL_TEXTURE_COUNT] = {
    "assets/LAB/wall/tile000.png",
    "assets/LAB/wall/tile065.png",
    "assets/LAB/wall/tile066.png",
    "assets/LAB/wall/tile067.png",
    "assets/LAB/wall/tile068.png",
    "assets/LAB/wall/tile069.png",
    "assets/LAB/wall/tile070.png",
    "assets/LAB/wall/tile071.png",
};

static uint32_t texture_color(
    const SDL_PixelFormatDetails *format,
    const uint8_t red,
    const uint8_t green,
    const uint8_t blue
) {
    return SDL_MapRGBA(format, NULL, red, green, blue, 255);
}

static bool load_texture(const int index, const char *path) {
    SDL_Surface *surface = IMG_Load(path);
    if (!surface) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,
            "Failed to load texture '%s': %s\n", path, SDL_GetError());
        return false;
    }

    SDL_Surface *converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA8888);
    SDL_DestroySurface(surface);
    if (!converted) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,
            "Failed to convert '%s': %s\n", path, SDL_GetError());
        return false;
    }

    if (converted->w != TEXTURE_WIDTH || converted->h != TEXTURE_HEIGHT) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "'%s' is %dx%d, expected %dx%d\n",
                path, converted->w, converted->h, TEXTURE_WIDTH, TEXTURE_HEIGHT);
        SDL_DestroySurface(converted);
        return false;
    }

    wall_textures[index] = (uint32_t*) malloc(TEXTURE_WIDTH * TEXTURE_HEIGHT * sizeof(uint32_t));
    if ( !wall_textures[index] ) {
        SDL_LogError(
            SDL_LOG_CATEGORY_APPLICATION,
            "Allocation failed for '%s'\n", path
        );
        SDL_DestroySurface(converted);
        return false;
    }

    memcpy(wall_textures[index], converted->pixels, TEXTURE_WIDTH * TEXTURE_HEIGHT * sizeof(uint32_t));
    SDL_DestroySurface(converted);
    return true;
}

bool texture_init(void) {
    for (int i = 0; i < WALL_TEXTURE_COUNT; ++i) {
        if (!load_texture(i, wall_texture_paths[i])) return false;
    }
    return true;
}

void texture_teardown(void) {
    for ( int i = 0; i < WALL_TEXTURE_COUNT; ++i ) {
        free(wall_textures[i]);
        wall_textures[i] = NULL;
    }
}

uint32_t texture_get_wall(const int id, const int x, const int y) {
    if (id < 0 || id >= WALL_TEXTURE_COUNT) {
        return 0xFF00FFFFu; // bright magenta missing texture
    }

    return wall_textures[id][TEXTURE_WIDTH * y + x];
}