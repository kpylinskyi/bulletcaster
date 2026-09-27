#include <SDL3/SDL.h>

#include <stdlib.h>
#include <stdbool.h>

#include "time.h"
#include "input.h"
#include "map.h"
#include "player.h"
#include "raycast.h"
#include "video.h"
#include "texture.h"

int main(int argc, char* argv[]) {
    (void) argc;
    (void) argv;

    int exit_code = EXIT_FAILURE;

    time_init();
    if (!video_init()) goto cleanup;
    if (!texture_init()) goto cleanup;
    if (!input_init()) goto cleanup;
    if (!player_init()) goto cleanup;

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

        raycast_render_wall();
    }

    exit_code = EXIT_SUCCESS;

cleanup:
    texture_teardown();
    video_teardown();
    SDL_Quit();

    return exit_code;
}
