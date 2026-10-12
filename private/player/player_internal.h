//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#ifndef BULLETCASTER_PLAYER_INTERNAL_H
#define BULLETCASTER_PLAYER_INTERNAL_H

#include <stdbool.h>

#include "core/mathutil.h"

typedef struct {
    Vector2 position;
    Vector2 direction;
    Vector2 plane;
    struct {
        double idle_phase;
        double bob_phase;
        double bob_offset;
        double tilt_offset;
        double shear_offset;
        bool crouch;
    } movement;
    double pitch_offset;
    double height_offset;
} PlayerState;

typedef struct {
    double half_width;
    double half_length;
    double walk_height;
    double crouch_height;
    double crouch_transition_speed;
    double idle_amplitude;
    double bob_amplitude_max;
    double bob_amplitude_min;
    double bob_stride_length;
    double bob_damping;
    double tilt_amplitude_max;
    double tilt_amplitude_min;
    double tilt_damping;
    double shear_amplitude_max;
    double shear_amplitude_min;
    double pitch_max;
    double base_speed;
    double run_multiplier;
    double rot_speed;
    double mouse_sensitivity;
} PlayerConfig;

void player_movement_update(PlayerState *state, const PlayerConfig *config, double dt);
void player_movement_move(PlayerState *state, const PlayerConfig *config, double move_distance);
void player_movement_strafe(PlayerState *state, const PlayerConfig *config, double strafe_distance);
void player_movement_crouch(PlayerState *state, const PlayerConfig *config, bool should_crouch, double dt);

void player_view_update(PlayerState *state, const PlayerConfig *config, double previous_x, double previous_y, double dt);
void player_view_rotate(PlayerState *state, double rot_speed);
void player_view_look(PlayerState *state, const PlayerConfig *config, float x_offset, float y_offset);
void player_view_bob(PlayerState *state, const PlayerConfig *config, double previous_x, double previous_y, double dt);

#endif //BULLETCASTER_PLAYER_INTERNAL_H
