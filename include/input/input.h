//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#ifndef BULLETCASTER_INPUT_H
#define BULLETCASTER_INPUT_H

#include <stdbool.h>

#include "SDL3/SDL_events.h"

bool input_init(void);

void input_handle_event(SDL_Event *event);

bool input_quit(void);
bool input_pause(void);
bool input_show_metrics(void);
bool input_show_depth(void);

bool input_move_forward(void);
bool input_move_backward(void);
bool input_strafe_left(void);
bool input_strafe_right(void);
bool input_rotate_left(void);
bool input_rotate_right(void);
bool input_run(void);
bool input_crouch(void);

float input_get_mouse_delta_x(void);
float input_get_mouse_delta_y(void);
void input_reset_mouse_deltas(void);

#endif //BULLETCASTER_INPUT_H
