#include <SDL3/SDL.h>
#include <stdio.h>

int main(int argc, char* argv[]) {

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL3 failed on initialize. SDL Error: %s\n", SDL_GetError());
        return 1;
    }

    printf("SDL3 ready\n");

    SDL_Quit();
    return 0;
}
