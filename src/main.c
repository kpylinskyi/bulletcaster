#include <SDL3/SDL.h>

#include <stdlib.h>
#include <stdbool.h>

#include "core/clock.h"
#include "core/metrics.h"
#include "input/input.h"
#include "player/player.h"
#include "core/rand.h"
#include "render/metrics_overlay.h"
#include "render/raycast.h"
#include "render/video.h"
#include "render/texture.h"
#include "audio/audio.h"

static bool relative_mouse_enabled = true;

int main(const int argc, char* argv[]) {
    (void) argc;
    (void) argv;

    int exit_code = EXIT_FAILURE;

    clock_init();
    metrics_init();
    rand_seed();

    if (!audio_init()) goto cleanup;
    if (!video_init()) goto cleanup;
    if (!texture_init()) goto cleanup;
    if (!raycast_init()) goto cleanup;
    if (!input_init()) goto cleanup;
    if (!player_init()) goto cleanup;

    video_set_mouse_relative_mode(true);

    SDL_Event event;

    while (!input_quit()) {
        const double dt = clock_tick();
        metrics_frame_begin();

        input_handle_event(&event);

        const bool should_enable_relative_mouse = !input_pause();
        if (relative_mouse_enabled != should_enable_relative_mouse) {
            video_set_mouse_relative_mode(should_enable_relative_mouse);
            relative_mouse_enabled = should_enable_relative_mouse;
            // frames spent paused don't render, don't let them skew the numbers
            metrics_reset();
        }

        if (!input_pause()) {
            metrics_section_begin(METRICS_SECTION_UPDATE);
            player_update(dt);
            metrics_section_end(METRICS_SECTION_UPDATE);

            metrics_section_begin(METRICS_SECTION_RENDER);
            raycast_set_depth_view(input_show_depth());
            raycast_render();
            metrics_section_end(METRICS_SECTION_RENDER);

            if (input_show_metrics()) {
                metrics_overlay_draw();
            }

            metrics_section_begin(METRICS_SECTION_PRESENT);
            video_present();
            metrics_section_end(METRICS_SECTION_PRESENT);
        }
    }

    exit_code = EXIT_SUCCESS;

cleanup:
    raycast_teardown();
    texture_teardown();
    video_teardown();
    audio_teardown();
    SDL_Quit();

    return exit_code;
}
