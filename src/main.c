#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "video.h"

int main(int argc, char* argv[]) {

    SDL_Event event;
    bool keys[SDL_SCANCODE_COUNT] = {false};

    bool quit = false;

    if (!video_init()) return 1;

    while (!quit) {
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    quit = true;
                    break;
                case SDL_EVENT_KEY_DOWN:
                    keys[event.key.scancode] = true;
                    break;
                case SDL_EVENT_KEY_UP:
                    keys[event.key.scancode] = false;
                    break;
                default:
                    break;
            }
        }

        const bool move_forward  = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
        const bool move_backward = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
        const bool strafe_left   = keys[SDL_SCANCODE_A];
        const bool strafe_right  = keys[SDL_SCANCODE_D];
        const bool turn_left     = keys[SDL_SCANCODE_LEFT]  || keys[SDL_SCANCODE_Q];
        const bool turn_right    = keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_E];

        if (move_forward) printf("Move forward\n");
        if (move_backward) printf("Move backward\n");
        if (strafe_left) printf("Strafe left\n");
        if (strafe_right) printf("Strafe right\n");
        if (turn_left) printf("Turn left\n");
        if (turn_right) printf("Turn right\n");

        video_clear();

        for (int y = 0; y < 300; y++) {
            for (int x = 0; x < 300; x++) {
                const bool checker = ((x / 20) + (y / 20)) % 2 == 0;
                video_draw_point( x, y, checker ? 0xFF3366FFu : 0xFF111111u );
            }
        }

        for (int x = 70; x < 100; ++x) {
            video_draw_vline( x, 110, 200, 0xFF3366FFu );
        }

        video_draw_rect( 20, 30, 50, 100, 0xFF3366FFu );

        video_present();

    }

    video_clear();

    SDL_Quit();
    return 0;
}
