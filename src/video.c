//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#include "video.h"

#include "SDL3/SDL_init.h"
#include "SDL3/SDL_render.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;
static uint32_t *framebuffer = NULL;

static const int GAME_WIDTH = 640;
static const int GAME_HEIGHT = 480;

bool video_init(void) {
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_INIT_VIDEO failed on initialize. SDL Error: %s\n", SDL_GetError());
        return false;
    }

    window = SDL_CreateWindow("Bullet Caster", GAME_WIDTH, GAME_HEIGHT, SDL_WINDOW_BORDERLESS);
    if (!window) {
        fprintf(stderr, "Window failed on initialize. SDL Error: %s\n", SDL_GetError());
        return false;
    }

    renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        fprintf(stderr, "Renderer failed on initialize. SDL Error: %s\n", SDL_GetError());
        return false;
    }

    SDL_SetRenderLogicalPresentation(renderer, GAME_WIDTH, GAME_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    framebuffer = (uint32_t*)malloc(GAME_WIDTH * GAME_HEIGHT * sizeof(uint32_t));
    if (!framebuffer) {
        fprintf(stderr, "Framebuffer failed on initialize.\n");
        return false;
    }

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, GAME_WIDTH, GAME_HEIGHT);
    if (!texture) {
        fprintf(stderr, "Texture failed on initialize. SDL Error: %s\n", SDL_GetError());
        return false;
    }

    return true;
}

void video_clear(void) {
    memset(framebuffer, 0, GAME_WIDTH * GAME_HEIGHT * sizeof(uint32_t));
}

void video_draw_point(int x_pos, int y_pos, uint32_t color) {
    if (x_pos < 0 || x_pos >= GAME_WIDTH || y_pos < 0 || y_pos >= GAME_HEIGHT) {
        return;
    }

    framebuffer[y_pos * GAME_WIDTH + x_pos] = color;
}

void video_draw_vline(int x_pos, int y_start, int y_end, uint32_t color) {
    if (x_pos < 0 || x_pos >= GAME_WIDTH) return;
    if (y_start > y_end) return;

    if (y_start < 0) y_start = 0;
    if (y_end >= GAME_HEIGHT) y_end = GAME_HEIGHT - 1;

    for (int y = y_start; y <= y_end; ++y) {
        framebuffer[y * GAME_WIDTH + x_pos] = color;
    }
}

void video_draw_rect(int x_pos, int y_pos, int width, int height, uint32_t color) {
    if (width <= 0 || height <= 0) return;

    for (int x = x_pos; x < x_pos + width; ++x) {
        video_draw_vline(x, y_pos, y_pos + height - 1, color);
    }
}


void video_present(void) {
    SDL_UpdateTexture(texture, NULL, framebuffer, GAME_WIDTH * (int)sizeof(uint32_t));

    SDL_SetRenderDrawColor(renderer, 111, 111, 111, 111);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);

    SDL_RenderPresent(renderer);
}

void video_teardown(void) {
    free(framebuffer);

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
}