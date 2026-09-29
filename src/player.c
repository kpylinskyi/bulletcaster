//
// Created by Kyrylo Pylinskyi on 27/08/2026.
//

#include "player.h"

#include <stdio.h>
#include <math.h>

#include "input.h"
#include "map.h"

static double player_pos_x;
static double player_pos_y;
static double player_dir_x;
static double player_dir_y;
static double player_plane_x;
static double player_plane_y;
static double player_bob_phase;
static double player_bob_offset;
static double player_tilt_offset;
static double player_pitch_offset;

static const double player_half_width = 0.2;
static const double player_half_height = 0.2;

static const double player_bob_amplitude_max = 6.0;
static const double player_bob_amplitude_min = 5.0;
static const double player_bob_stride_length = 1.4;
static const double player_bob_damping = 10.0;

static const double player_tilt_amplitude_max = 0.004;
static const double player_tilt_amplitude_min = 0.001;
static const double player_tilt_damping = 10.0;

static const double player_pitch_max = 0.698;

static bool player_collides_at(const double pos_x, const double pos_y) {
    const int min_x = (int) floor(pos_x - player_half_width);
    const int max_x = (int) floor(pos_x + player_half_width);
    const int min_y = (int) floor(pos_y - player_half_height);
    const int max_y = (int) floor(pos_y + player_half_height);

    for (int tile_y = min_y; tile_y <= max_y; ++tile_y) {
        for (int tile_x = min_x; tile_x <= max_x; ++tile_x)
            if (map_get(tile_x, tile_y) != 0) return true;
    }

    return false;
}

bool player_init(void)
{
    player_pos_x = 4.0;
    player_pos_y = 3.0;

    player_dir_x = -1.0; // Facing direction
    player_dir_y = 0.0;

    player_plane_x = 0.0;
    player_plane_y = 0.66; // FOV

    player_bob_phase = 0.0;
    player_bob_offset = 0.0;

    player_tilt_offset = 0.0;

    player_pitch_offset = 0.0;

    return true;
}

void player_update(const double dt)
{
    const float rand_t = SDL_randf();

    const double base_speed = 3.0;
    const double run_multiplier = 2.0;
    const double rot_speed = 2.0;
    const double mouse_sensitivity = 0.002;

    const double speed = input_run() ? base_speed * run_multiplier : base_speed;

    const double old_pos_x = player_pos_x;
    const double old_pos_y = player_pos_y;

    if (input_move_forward())  player_move(speed * dt);
    if (input_move_backward()) player_move(-speed * dt);

    if (input_strafe_right()) player_strafe(speed * dt);
    if (input_strafe_left())  player_strafe(-speed * dt);

    if (input_rotate_right()) player_rotate(-rot_speed * dt);
    if (input_rotate_left())  player_rotate(rot_speed * dt);

    // mouse
    player_rotate(input_get_mouse_delta_x() * mouse_sensitivity);
    player_pitch_offset += input_get_mouse_delta_y() * mouse_sensitivity;
    player_pitch_offset = player_pitch_offset > player_pitch_max ? player_pitch_max
                            : player_pitch_offset < -player_pitch_max ? -player_pitch_max : player_pitch_offset;

    const double distance_moved = hypot(
        player_pos_x - old_pos_x,
        player_pos_y - old_pos_y
    );

    if (distance_moved > 0.0) {
        player_bob_phase += distance_moved * 6.283185307179586 / player_bob_stride_length;

        const double bob_amplitude = input_run() ? player_bob_amplitude_max
            : player_bob_amplitude_min + (double) rand_t * ( player_bob_amplitude_max - player_bob_amplitude_min );
        const double tilt_amplitude = input_run() ? player_tilt_amplitude_max
            : player_tilt_amplitude_min + (double) rand_t * ( player_tilt_amplitude_max - player_tilt_amplitude_min );

        player_bob_offset = sin(player_bob_phase) * bob_amplitude;
        player_tilt_offset = cos(player_bob_phase) * tilt_amplitude;
    } else {
        player_bob_offset *= exp(-player_bob_damping * dt);
        player_tilt_offset *= exp(-player_tilt_damping * dt);
    }
}

void player_move(const double move_distance) {
    const double new_x = player_pos_x + player_dir_x * move_distance;
    const double new_y = player_pos_y + player_dir_y * move_distance;

    if (!player_collides_at(new_x, player_pos_y)) player_pos_x = new_x;
    if (!player_collides_at(player_pos_x, new_y)) player_pos_y = new_y;
}

void player_strafe(const double strafe_distance) {
    const double new_x = player_pos_x + player_plane_x * strafe_distance;
    const double new_y = player_pos_y + player_plane_y * strafe_distance;

    if (!player_collides_at(new_x, player_pos_y)) player_pos_x = new_x;
    if (!player_collides_at(player_pos_x, new_y)) player_pos_y = new_y;
}

void player_rotate(const double rot_speed) {
    const double rot_cos = cos(rot_speed);
    const double rot_sin = sin(rot_speed);

    const double new_dir_x = player_dir_x * rot_cos - player_dir_y * rot_sin;
    const double new_dir_y = player_dir_x * rot_sin + player_dir_y * rot_cos;

    const double new_plane_x = player_plane_x * rot_cos - player_plane_y * rot_sin;
    const double new_plane_y = player_plane_x * rot_sin + player_plane_y * rot_cos;

    player_dir_x = new_dir_x;
    player_dir_y = new_dir_y;

    player_plane_x = new_plane_x;
    player_plane_y = new_plane_y;
}

double player_get_pos_x(void) {
    return player_pos_x;
}

double player_get_pos_y(void) {
    return player_pos_y;
}

double player_get_dir_x(void) {
    return player_dir_x;
}

double player_get_dir_y(void) {
    return player_dir_y;
}

double player_get_plane_x(void) {
    return player_plane_x;
}

double player_get_plane_y(void) {
    return player_plane_y;
}

double player_get_bob_offset(void) {
    return player_bob_offset;
}

double player_get_tilt_offset(void) {
    return player_tilt_offset;
}

double player_get_pitch_offset(void) {
    return player_pitch_offset;
}

void player_dump(void) {
    printf(
        "pos=(%.6f, %.6f) dir=(%.12f, %.12f) plane=(%.12f, %.12f)\n",
        player_pos_x,
        player_pos_y,
        player_dir_x,
        player_dir_y,
        player_plane_x,
        player_plane_y
    );
}

void player_dump_map(void) {
    for (int x = 0; x < 24; ++x) {
        for (int y = 0; y < 24; ++y) {
            if ((int) player_pos_x == x && (int) player_pos_y == y) printf("X\t");
            else printf("%d\t", map_get(x, y));
        }
        printf("\n");
    }
    printf("\n\n");
}
