#include <SDL3/SDL.h>

#include <stdlib.h>
#include <stdbool.h>

#include "core/clock.h"
#include "input/input.h"
#include "player/player.h"
#include "core/rand.h"
#include "render/raycast.h"
#include "render/video.h"
#include "render/video_effects.h"
#include "render/texture.h"
#include "audio/audio.h"

static bool relative_mouse_enabled = true;

int main(const int argc, char* argv[]) {
    (void) argc;
    (void) argv;

    int exit_code = EXIT_FAILURE;

    clock_init();
    rand_seed();

    if (!audio_init()) goto cleanup;
    if (!video_init()) goto cleanup;
    if (!video_effects_init()) goto cleanup;
    if (!texture_init()) goto cleanup;
    if (!input_init()) goto cleanup;
    if (!player_init()) goto cleanup;

    video_set_mouse_relative_mode(true);

    SDL_Event event;

    while (!input_quit()) {
        const double dt = clock_tick();

        input_handle_event(&event);

        const bool should_enable_relative_mouse = !input_pause();
        if (relative_mouse_enabled != should_enable_relative_mouse) {
            video_set_mouse_relative_mode(should_enable_relative_mouse);
            relative_mouse_enabled = should_enable_relative_mouse;
        }

        if (!input_pause()) {
            player_update(dt);

            raycast_render();
        }
    }

    exit_code = EXIT_SUCCESS;

cleanup:
    texture_teardown();
    video_effects_teardown();
    video_teardown();
    audio_teardown();
    SDL_Quit();

    return exit_code;
}
