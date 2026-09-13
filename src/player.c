//
// Created by Kyrylo Pylinskyi on 27/08/2026.
//

#include "player.h"

#include <stdio.h>
#include <math.h>

#include "input.h"
#include "map.h"

static double player_pos_x = 4.0;
static double player_pos_y = 3.0;
static double player_dir_x = -1.0; // Facing direction
static double player_dir_y = 0.0;
static double player_plane_x = 0.0;
static double player_plane_y = 0.66; // FOV

bool player_init(void)
{
    if (!input_init()) return false;
    if (!map_init()) return false;

    player_pos_x = 4.0;
    player_pos_y = 3.0;

    player_dir_x = -1.0;
    player_dir_y = 0.0;

    player_plane_x = 0.0;
    player_plane_y = 0.66;

    return true;
}

void player_update(const double dt)
{
    const double base_speed = 3.0;
    const double run_multiplier = 2.0;
    const double rot_speed = 2.0;

    const double speed = input_run() ? base_speed * run_multiplier : base_speed;

    if (input_move_forward())  player_move(speed * dt);
    if (input_move_backward()) player_move(-speed * dt);

    if (input_strafe_right()) player_strafe(speed * dt);
    if (input_strafe_left())  player_strafe(-speed * dt);

    if (input_rotate_right()) player_rotate(-rot_speed * dt);
    if (input_rotate_left())  player_rotate(rot_speed * dt);
}

void player_move(const double move_speed) {
    const double new_x = player_pos_x + player_dir_x * move_speed;
    const double new_y = player_pos_y + player_dir_y * move_speed;

    if (map_get( (int) new_x, (int) player_pos_y ) == FLOOR) player_pos_x = new_x;
    if (map_get( (int) player_pos_x, (int) new_y ) == FLOOR) player_pos_y = new_y;
}

void player_strafe(const double strafe_speed) {
    const double new_x = player_pos_x + player_plane_x * strafe_speed;
    const double new_y = player_pos_y + player_plane_y * strafe_speed;

    if (map_get( (int) new_x, (int) player_pos_y ) == FLOOR) player_pos_x = new_x;
    if (map_get( (int) player_pos_x, (int) new_y ) == FLOOR) player_pos_y = new_y;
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
