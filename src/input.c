//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#include "input.h"

#include "SDL3/SDL.h"

static const bool *keyboard_keys;

bool input_init(void) {
    keyboard_keys = SDL_GetKeyboardState(NULL);
    return keyboard_keys != NULL;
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
    return keyboard_keys[SDL_SCANCODE_LSHIFT];
}