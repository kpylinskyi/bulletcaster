#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdbool.h>

#include "time.h"
#include "raycast.h"
#include "player.h"
#include "video.h"

int main(int argc, char* argv[]) {
    time_init();
    if (!raycast_init()) return false;
    if (!player_init()) return false;

    SDL_Event event;
    bool quit = false;

    while (!quit) {
        const double dt = time_tick();

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT)
                quit = true;

            if (event.type == SDL_EVENT_KEY_DOWN)
                SDL_LogInfo(
                    SDL_LOG_CATEGORY_INPUT,
                    "Key down: %s",
                    SDL_GetKeyName(event.key.key)
                );
        }

        player_update(dt);

        raycast_render();
    }

    video_teardown();
    SDL_Quit();

    return 0;
}
