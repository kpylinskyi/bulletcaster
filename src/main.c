#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

void put_pixel(uint32_t *framebuffer, int width, int height, int x, int y, uint32_t color) {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return;
    }

    framebuffer[y * width + x] = color;
}

int main(int argc, char* argv[]) {

    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Texture *texture = NULL;

    SDL_Event event;

    uint32_t *framebuffer = NULL;

    const int GAME_WIDTH = 640;
    const int GAME_HEIGHT = 400;

    bool quit = false;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL3 failed on initialize. SDL Error: %s\n", SDL_GetError());
        return 1;
    }

    printf("SDL3 ready\n");

    window = SDL_CreateWindow("BC", GAME_WIDTH, GAME_HEIGHT, SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "Window failed on initialize. SDL Error: %s\n", SDL_GetError());
        return 1;
    }

    renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        fprintf(stderr, "Renderer failed on initialize. SDL Error: %s\n", SDL_GetError());
        return 1;
    }

    framebuffer = (uint32_t*)malloc(GAME_WIDTH * GAME_HEIGHT * sizeof(uint32_t));
    if (!framebuffer) {
        fprintf(stderr, "Framebuffer failed on initialize.\n");
        return 1;
    }

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, GAME_WIDTH, GAME_HEIGHT);
    if (!texture) {
        fprintf(stderr, "Texture failed on initialize. SDL Error: %s\n", SDL_GetError());
        return 1;
    }



    while (!quit) {
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    quit = true;
                    break;
                default:
                    break;
            }
        }

        for (int y = 0; y < GAME_HEIGHT; y++) {
            for (int x = 0; x < GAME_WIDTH; x++) {
                const bool checker = ((x / 20) + (y / 20)) % 2 == 0;
                put_pixel(framebuffer, GAME_WIDTH, GAME_HEIGHT, x, y, checker ? 0xFF3366FFu : 0xFF111111u);
            }
        }

        SDL_SetRenderDrawColor(renderer, 122, 111, 133, 225);
        SDL_RenderClear(renderer);

        SDL_UpdateTexture(texture, NULL, framebuffer, GAME_WIDTH * (int) sizeof(uint32_t));
        SDL_RenderTexture(renderer, texture, NULL, NULL);

        SDL_RenderPresent(renderer);
    }

    free(framebuffer);

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    SDL_Quit();
    return 0;
}
