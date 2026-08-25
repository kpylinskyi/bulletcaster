#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdbool.h>

#include "video.h"
#include "input.h"

int main(int argc, char* argv[]) {
    if (!video_init()) return 1;
    if (!input_init()) return 1;

    SDL_SetLogPriority(SDL_LOG_CATEGORY_INPUT, SDL_LOG_PRIORITY_INFO);

    SDL_Event event;
    bool quit = false;

    while (!quit) {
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

        if (input_move_forward()) printf("Move forward\n");
        if (input_move_backward()) printf("Move backward\n");
        if (input_strafe_left()) printf("Strafe left\n");
        if (input_strafe_right()) printf("Strafe right\n");
        if (input_turn_left()) printf("Turn left\n");
        if (input_turn_right()) printf("Turn right\n");

        video_clear();

        for (int y = 0; y < 300; y++) {
            for (int x = 0; x < 300; x++) {
                const bool checker = ((x / 20) + (y / 20)) % 2 == 0;
                video_draw_point( x, y, checker ? 0xFF3366FFu : 0xFF111111u );
            }
        }

        for (int x = -70; x < 100; ++x) {
            video_draw_vline( x, 110, 200, 0xFF3366FFu );
        }

        video_draw_rect( 20, -30, 50, 100, 0xFF3366FFu );

        video_present();
    }

    video_teardown();
    SDL_Quit();

    return 0;
}
