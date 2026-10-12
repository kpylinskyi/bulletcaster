//
// Created by Kyrylo Pylinskyi on 27/08/2026.
//

#ifndef BULLETCASTER_PLAYER_H
#define BULLETCASTER_PLAYER_H

#include <stdbool.h>

bool player_init(void);
void player_update(double dt);

void player_move(double move_distance);
void player_strafe(double strafe_distance);
void player_rotate(double rot_speed);
void player_look(float x_offset, float y_offset);
void player_bob(double previous_x, double previous_y, double dt);

double player_get_pos_x(void);
double player_get_pos_y(void);

double player_get_dir_x(void);
double player_get_dir_y(void);

double player_get_plane_x(void);
double player_get_plane_y(void);

double player_get_bob_offset(void);
double player_get_tilt_offset(void);
double player_get_shear_offset(void);
double player_get_pitch_offset(void);
double player_get_height_offset(void);

void player_dump(void);
void player_dump_map(void);


#endif //BULLETCASTER_PLAYER_H
