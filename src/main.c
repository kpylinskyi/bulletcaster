#include <SDL3/SDL.h>
#include <stdio.h>

int main(int argc, char* argv[]) {
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    const int GAME_WIDTH = 640;
    const int GAME_HEIGHT = 480;
    bool quit = false;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL3 failed on initialize. SDL Error: %s\n", SDL_GetError());
        return 1;
    }

    printf("SDL3 ready\n");

    window = SDL_CreateWindow("BC", GAME_WIDTH, GAME_HEIGHT, SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "Window failed on initialize. SDL Error: %s\n", SDL_GetError());
    }

    renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        fprintf(stderr, "Renderer failed on initialize. SDL Error: %s\n", SDL_GetError());
    }

    while (!quit) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    quit = true;
                    break;
                default:
                    break;
            }
        }
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    SDL_Quit();
    return 0;
}
