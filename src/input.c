//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#include "input.h"

#include "SDL3/SDL_scancode.h"

static bool input_keys[SDL_SCANCODE_COUNT] = {false};

void input_handle_event(const SDL_Event *event) {
    switch (event->type) {
        case SDL_EVENT_KEY_DOWN:
            input_keys[event->key.scancode] = true;
            break;
        case SDL_EVENT_KEY_UP:
            input_keys[event->key.scancode] = false;
            break;
        default:
            break;
    }
}

bool input_move_forward(void) { return input_keys[SDL_SCANCODE_W] || input_keys[SDL_SCANCODE_UP]; }
bool input_move_backward(void) { return input_keys[SDL_SCANCODE_S] || input_keys[SDL_SCANCODE_DOWN]; }
bool input_strafe_left(void) { return input_keys[SDL_SCANCODE_A]; }
bool input_strafe_right(void) { return input_keys[SDL_SCANCODE_D]; }
bool input_turn_left(void) { return input_keys[SDL_SCANCODE_LEFT]  || input_keys[SDL_SCANCODE_Q]; }
bool input_turn_right(void) { return input_keys[SDL_SCANCODE_RIGHT] || input_keys[SDL_SCANCODE_E]; }