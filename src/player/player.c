//
// Created by Kyrylo Pylinskyi on 27/08/2026.
//

#include "player/player.h"
#include "player/player_internal.h"

#include <stdio.h>

#include "world/world.h"

static PlayerState player_state;

static const PlayerConfig player_config = {
    .half_width = 0.2,
    .half_length = 0.2,
    .walk_height = 0.5,
    .crouch_height = 0.3,
    .crouch_transition_speed = 1.0,
    .idle_amplitude = 1.0,
    .bob_amplitude_max = 6.0,
    .bob_amplitude_min = 5.0,
    .bob_stride_length = 1.4,
    .bob_damping = 10.0,
    .tilt_amplitude_max = 0.004,
    .tilt_amplitude_min = 0.001,
    .tilt_damping = 10.0,
    .shear_amplitude_max = 0.004,
    .shear_amplitude_min = 0.001,
    .pitch_max = 0.698,
    .base_speed = 3.0,
    .run_multiplier = 2.0,
    .rot_speed = 2.0,
    .mouse_sensitivity = 0.002,
};

bool player_init(void)
{
    player_state = (PlayerState) {
        .position = { .x = 2.0, .y = 2.0 },
        .direction = { .x = -1.0, .y = 0.0 }, // Facing direction
        .plane = { .x = 0.0, .y = 0.66 }, // FOV
        .movement = {
            .idle_phase = 0.0,
            .bob_phase = 0.0,
            .bob_offset = 0.0,
            .tilt_offset = 0.0,
            .shear_offset = 0.0,
            .crouch = false,
        },
        .pitch_offset = 0.0,
        .height_offset = player_config.walk_height,
    };

    return true;
}

void player_update(const double dt)
{
    const double previous_x = player_state.position.x;
    const double previous_y = player_state.position.y;

    player_movement_update(&player_state, &player_config, dt);
    player_view_update(&player_state, &player_config, previous_x, previous_y, dt);
}

void player_move(const double move_distance) {
    player_movement_move(&player_state, &player_config, move_distance);
}

void player_strafe(const double strafe_distance) {
    player_movement_strafe(&player_state, &player_config, strafe_distance);
}

void player_rotate(const double rot_speed) {
    player_view_rotate(&player_state, rot_speed);
}

void player_look(const float x_offset, const float y_offset) {
    player_view_look(&player_state, &player_config, x_offset, y_offset);
}

void player_bob(const double previous_x, const double previous_y, const double dt) {
    player_view_bob(&player_state, &player_config, previous_x, previous_y, dt);
}

double player_get_pos_x(void) {
    return player_state.position.x;
}

double player_get_pos_y(void) {
    return player_state.position.y;
}

double player_get_dir_x(void) {
    return player_state.direction.x;
}

double player_get_dir_y(void) {
    return player_state.direction.y;
}

double player_get_plane_x(void) {
    return player_state.plane.x;
}

double player_get_plane_y(void) {
    return player_state.plane.y;
}

double player_get_bob_offset(void) {
    return player_state.movement.bob_offset;
}

double player_get_tilt_offset(void) {
    return player_state.movement.tilt_offset;
}

double player_get_shear_offset(void) {
    return player_state.movement.shear_offset;
}

double player_get_pitch_offset(void) {
    return player_state.pitch_offset;
}

double player_get_height_offset(void) {
    return player_state.height_offset;
}

void player_dump(void) {
    printf(
        "pos=(%.6f, %.6f) dir=(%.12f, %.12f) plane=(%.12f, %.12f)\n",
        player_state.position.x,
        player_state.position.y,
        player_state.direction.x,
        player_state.direction.y,
        player_state.plane.x,
        player_state.plane.y
    );
}

void player_dump_map(void) {
    for (int x = 0; x < 24; ++x) {
        for (int y = 0; y < 24; ++y) {
            if ((int) player_state.position.x == x && (int) player_state.position.y == y) printf("X\t");
            else printf("%d\t", world_get_map(x, y));
        }
        printf("\n");
    }
    printf("\n\n");
}
