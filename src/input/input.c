//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#include "input/input.h"

#include "SDL3/SDL.h"

static bool quit = false;
static bool pause = false;
static bool show_metrics = true;
static bool show_depth = false;
static const bool *keyboard_keys;
static float mouse_delta_x;
static float mouse_delta_y;

bool input_init(void) {
    keyboard_keys = SDL_GetKeyboardState(NULL);
    return keyboard_keys != NULL;
}

void input_handle_event(SDL_Event *event) {
    while (SDL_PollEvent(event)) {
        switch (event->type) {
            case SDL_EVENT_QUIT:
                quit = true;
                break;

            case SDL_EVENT_KEY_DOWN:
                SDL_LogInfo(
                    SDL_LOG_CATEGORY_INPUT,
                    "Key down: %s",
                    SDL_GetKeyName(event->key.key)
                );

                if (!event->key.repeat && event->key.scancode == SDL_SCANCODE_ESCAPE) {
                    pause = !pause;
                }

                if (!event->key.repeat && event->key.scancode == SDL_SCANCODE_F3) {
                    show_metrics = !show_metrics;
                }

                if (!event->key.repeat && event->key.scancode == SDL_SCANCODE_F4) {
                    show_depth = !show_depth;
                }

                break;

            case SDL_EVENT_MOUSE_MOTION:
                if ( input_pause() ) break;

                mouse_delta_x += -event->motion.xrel;
                mouse_delta_y += -event->motion.yrel;
                break;

            default:
                break;
        }
    }
}

bool input_quit(void) {
    return quit;
}

bool input_pause(void) {
    return pause;
}

bool input_show_metrics(void) {
    return show_metrics;
}

bool input_show_depth(void) {
    return show_depth;
}

bool input_move_forward(void) {
    return keyboard_keys[SDL_SCANCODE_W]
        || keyboard_keys[SDL_SCANCODE_UP];
}

bool input_move_backward(void) {
    return keyboard_keys[SDL_SCANCODE_S]
        || keyboard_keys[SDL_SCANCODE_DOWN];
}

bool input_strafe_left(void) {
    return keyboard_keys[SDL_SCANCODE_A];
}

bool input_strafe_right(void) {
    return keyboard_keys[SDL_SCANCODE_D];
}

bool input_rotate_left(void) {
    return keyboard_keys[SDL_SCANCODE_LEFT]
        || keyboard_keys[SDL_SCANCODE_Q];
}

bool input_rotate_right(void) {
    return keyboard_keys[SDL_SCANCODE_RIGHT]
        || keyboard_keys[SDL_SCANCODE_E];
}

bool input_run(void) {
    return !input_crouch() && keyboard_keys[SDL_SCANCODE_LSHIFT];
}

bool input_crouch(void) {
    return keyboard_keys[SDL_SCANCODE_LCTRL] || keyboard_keys[SDL_SCANCODE_C];
}

float input_get_mouse_delta_x(void) {
    return mouse_delta_x;
}

float input_get_mouse_delta_y(void) {
    return mouse_delta_y;
}

void input_reset_mouse_deltas(void) {
    mouse_delta_x = 0.0f;
    mouse_delta_y = 0.0f;
}