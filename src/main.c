#include <SDL3/SDL.h>

#include <stdlib.h>
#include <stdbool.h>

#include "core/clock.h"
#include "core/metrics.h"
#include "input/input.h"
#include "player/player.h"
#include "core/rand.h"
#include "render/overlay/metrics_overlay.h"
#include "render/frame.h"
#include "render/frame_view.h"
#include "render/renderer_2d.h"
#include "render/renderer_3d.h"
#include "render/video.h"
#include "audio/audio.h"

static bool relative_mouse_enabled = true;

int main(const int argc, char* argv[]) {
    bool force_cpu = false;
    for (int i = 1; i < argc; ++i) {
        if (SDL_strcmp(argv[i], "--force-cpu") == 0) {
            force_cpu = true;
        }
    }

    int exit_code = EXIT_FAILURE;

    clock_init();
    metrics_init();
    rand_seed();

    if (!audio_init()) goto cleanup;
    if (!video_init(force_cpu)) goto cleanup;
    if (!renderer_3d_init()) goto cleanup;
    if (!renderer_2d_init()) goto cleanup;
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

            metrics_section_begin(METRICS_SECTION_SUBMIT);
            const FrameView view = frame_view_build();
            renderer_3d_set_depth_view(input_show_depth());
            const bool frame_ready = renderer_3d_render(&view);
            metrics_section_end(METRICS_SECTION_SUBMIT);

            if (frame_ready && input_show_metrics()) {
                metrics_overlay_draw();
            }

            metrics_section_begin(METRICS_SECTION_PRESENT);
            frame_present(&view);
            metrics_section_end(METRICS_SECTION_PRESENT);
        }
    }

    exit_code = EXIT_SUCCESS;

cleanup:
    renderer_2d_teardown();
    renderer_3d_teardown();
    video_teardown();
    audio_teardown();
    SDL_Quit();

    return exit_code;
}
