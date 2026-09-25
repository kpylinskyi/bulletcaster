//
// Created by Kyrylo Pylinskyi on 24/09/2026.
//

#include "texture.h"

#include <stdlib.h>
#include <SDL3/SDL.h>

static uint32_t texture_color(
    const SDL_PixelFormatDetails *format,
    const uint8_t red,
    const uint8_t green,
    const uint8_t blue
) {
    return SDL_MapRGBA(format, NULL, red, green, blue, 255);
}

bool texture_init(void) {
    const SDL_PixelFormatDetails *format = SDL_GetPixelFormatDetails(SDL_PIXELFORMAT_RGBA8888);
    if (!format) {
        SDL_LogError(
            SDL_LOG_CATEGORY_APPLICATION,
            "Failed to get RGBA8888 pixel format details: %s",
            SDL_GetError()
        );

        return false;
    }

    for ( int i = 0; i < TEXTURE_COUNT; ++i ) {
        textures[i] = (uint32_t*) malloc(TEXTURE_WIDTH * TEXTURE_HEIGHT * sizeof(uint32_t));
        if ( !textures[i] ) {
            SDL_LogError(
                SDL_LOG_CATEGORY_APPLICATION,
                "Failed to allocate texture buffer"
            );

            return false;
        }
    }

    //generate some textures
    for(int x = 0; x < TEXTURE_WIDTH; x++)
        for(int y = 0; y < TEXTURE_HEIGHT; y++)
        {
            int xorcolor = (x * 256 / TEXTURE_WIDTH) ^ (y * 256 / TEXTURE_HEIGHT);
            //int xcolor = x * 256 / TEXTURE_WIDTH;
            int ycolor = y * 256 / TEXTURE_HEIGHT;
            int xycolor = y * 128 / TEXTURE_HEIGHT + x * 128 / TEXTURE_WIDTH;
            const bool red_cross = x != y && x != TEXTURE_HEIGHT - y;
            const bool brick = x % 16 && y % 16;

            textures[0][TEXTURE_WIDTH * y + x] = texture_color(format, red_cross ? 254 : 0, 0, 0);
            textures[1][TEXTURE_WIDTH * y + x] = texture_color(format, xycolor, xycolor, xycolor);
            textures[2][TEXTURE_WIDTH * y + x] = texture_color(format, xycolor, xycolor, 0);
            textures[3][TEXTURE_WIDTH * y + x] = texture_color(format, xorcolor, xorcolor, xorcolor);
            textures[4][TEXTURE_WIDTH * y + x] = texture_color(format, 0, xorcolor, 0);
            textures[5][TEXTURE_WIDTH * y + x] = texture_color(format, brick ? 192 : 0, 0, 0);
            textures[6][TEXTURE_WIDTH * y + x] = texture_color(format, ycolor, 0, 0);
            textures[7][TEXTURE_WIDTH * y + x] = texture_color(format, 128, 128, 128);
        }

    return true;
}

void texture_teardown(void) {
    for ( int i = 0; i < TEXTURE_COUNT; ++i ) {
        free(textures[i]);
        textures[i] = NULL;
    }
}

uint32_t texture_get(const int texture_id, const int texture_x, const int texture_y) {
    return textures[texture_id][TEXTURE_WIDTH * texture_y + texture_x];
}