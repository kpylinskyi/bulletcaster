//
// Created by Kyrylo Pylinskyi on 27/08/2026.
//

#include "player/player.h"
#include "audio/audio_effects_footstep.h"

#include <stdio.h>
#include <math.h>

#include "core/mathutil.h"
#include "core/rand.h"
#include "input/input.h"
#include "world/map.h"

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
    } movement;
    double pitch_offset;
} PlayerState;

typedef struct {
    double half_width;
    double half_height;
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

static PlayerState player_state;

static const PlayerConfig player_config = {
    .half_width = 0.2,
    .half_height = 0.2,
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

static bool player_collides_at(const double pos_x, const double pos_y) {
    const int min_x = (int) floor(pos_x - player_config.half_width);
    const int max_x = (int) floor(pos_x + player_config.half_width);
    const int min_y = (int) floor(pos_y - player_config.half_height);
    const int max_y = (int) floor(pos_y + player_config.half_height);

    for (int tile_y = min_y; tile_y <= max_y; ++tile_y) {
        for (int tile_x = min_x; tile_x <= max_x; ++tile_x)
            if (map_get(tile_x, tile_y) != 0) return true;
    }

    return false;
}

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
        },
        .pitch_offset = 0.0,
    };

    return true;
}

void player_update(const double dt)
{
    const double speed = input_run()
        ? player_config.base_speed * player_config.run_multiplier
        : player_config.base_speed;

    const double prev_pos_x = player_get_pos_x();
    const double prev_pos_y = player_get_pos_y();

    if (input_move_forward())  player_move(speed * dt);
    if (input_move_backward()) player_move(-speed * dt);

    if (input_strafe_right()) player_strafe(speed * dt);
    if (input_strafe_left())  player_strafe(-speed * dt);

    if (input_rotate_right()) player_rotate(-player_config.rot_speed * dt);
    if (input_rotate_left())  player_rotate(player_config.rot_speed * dt);

    player_look(input_get_mouse_delta_x(), input_get_mouse_delta_y());

    player_bob(prev_pos_x, prev_pos_y, dt);
}

void player_move(const double move_distance) {
    const double new_x = player_state.position.x + player_state.direction.x * move_distance;
    const double new_y = player_state.position.y + player_state.direction.y * move_distance;

    if (!player_collides_at(new_x, player_state.position.y)) player_state.position.x = new_x;
    if (!player_collides_at(player_state.position.x, new_y)) player_state.position.y = new_y;
}

void player_strafe(const double strafe_distance) {
    const double new_x = player_state.position.x + player_state.plane.x * strafe_distance;
    const double new_y = player_state.position.y + player_state.plane.y * strafe_distance;

    if (!player_collides_at(new_x, player_state.position.y)) player_state.position.x = new_x;
    if (!player_collides_at(player_state.position.x, new_y)) player_state.position.y = new_y;
}

void player_rotate(const double rot_speed) {
    const double rot_cos = cos(rot_speed);
    const double rot_sin = sin(rot_speed);

    const double new_dir_x = player_state.direction.x * rot_cos - player_state.direction.y * rot_sin;
    const double new_dir_y = player_state.direction.x * rot_sin + player_state.direction.y * rot_cos;

    const double new_plane_x = player_state.plane.x * rot_cos - player_state.plane.y * rot_sin;
    const double new_plane_y = player_state.plane.x * rot_sin + player_state.plane.y * rot_cos;

    player_state.direction.x = new_dir_x;
    player_state.direction.y = new_dir_y;

    player_state.plane.x = new_plane_x;
    player_state.plane.y = new_plane_y;
}

void player_look(const float x_offset, const float y_offset) {
    player_rotate(x_offset * player_config.mouse_sensitivity);
    player_state.pitch_offset += y_offset * player_config.mouse_sensitivity;
    player_state.pitch_offset = CLAMP(
        player_state.pitch_offset,
        -player_config.pitch_max,
        player_config.pitch_max
    );

    input_reset_mouse_deltas();
}

void player_bob(const double previous_x, const double previous_y, const double dt) {
    const double distance_moved = hypot(
        player_state.position.x - previous_x,
        player_state.position.y - previous_y
    );

    if (distance_moved > 0.0) {
        const double prev_bob_phase = player_state.movement.bob_phase;
        player_state.movement.bob_phase += distance_moved * TAU / player_config.bob_stride_length;

        if (floor(player_state.movement.bob_phase / TAU) > floor(prev_bob_phase / TAU)) {
            audio_play_footstep(FOOTSTEP_CONCRETE);
        }

        const double bob_amplitude = input_run() ? player_config.bob_amplitude_max
            : RAND_RANGE(player_config.bob_amplitude_min, player_config.bob_amplitude_max);
        const double tilt_amplitude = input_run() ? player_config.tilt_amplitude_max
            : RAND_RANGE(player_config.tilt_amplitude_min, player_config.tilt_amplitude_max);
        const double shear_amplitude = input_run() ? player_config.shear_amplitude_max
            : RAND_RANGE(player_config.shear_amplitude_min, player_config.shear_amplitude_max);

        player_state.movement.bob_offset = sin(player_state.movement.bob_phase) * bob_amplitude;
        player_state.movement.tilt_offset = cos(player_state.movement.bob_phase) * tilt_amplitude;
        player_state.movement.shear_offset = cos(player_state.movement.bob_phase) * shear_amplitude;
    } else {
        player_state.movement.idle_phase += TAU * dt / 4.0;  // one breath every 4 seconds
        player_state.movement.bob_offset =
            sin(player_state.movement.idle_phase) * player_config.idle_amplitude;
    }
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
            else printf("%d\t", map_get(x, y));
        }
        printf("\n");
    }
    printf("\n\n");
}
