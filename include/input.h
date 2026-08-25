//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#ifndef BULLETCASTER_INPUT_H
#define BULLETCASTER_INPUT_H

#include <stdbool.h>

#include "SDL3/SDL_events.h"

void input_handle_event(const SDL_Event *event);

bool input_move_forward(void);
bool input_move_backward(void);
bool input_strafe_left(void);
bool input_strafe_right(void);
bool input_turn_left(void);
bool input_turn_right(void);

#endif //BULLETCASTER_INPUT_H
