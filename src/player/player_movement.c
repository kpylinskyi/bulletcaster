//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#include "player/player_internal.h"

#include <math.h>

#include "input/input.h"
#include "world/world.h"

static bool player_collides_at(const PlayerConfig *config, const double pos_x, const double pos_y) {
    const int min_x = (int) floor(pos_x - config->half_width);
    const int max_x = (int) floor(pos_x + config->half_width);
    const int min_y = (int) floor(pos_y - config->half_length);
    const int max_y = (int) floor(pos_y + config->half_length);

    for (int tile_y = min_y; tile_y <= max_y; ++tile_y) {
        for (int tile_x = min_x; tile_x <= max_x; ++tile_x) {
            if (world_get_map(tile_x, tile_y) != 0) {
                return true;
            }
        }
    }

    return false;
}

void player_movement_update(PlayerState *state, const PlayerConfig *config, const double dt) {
    const double speed = input_run()
        ? config->base_speed * config->run_multiplier
        : config->base_speed;

    if (input_move_forward()) {
        player_movement_move(state, config, speed * dt);
    }
    if (input_move_backward()) {
        player_movement_move(state, config, -speed * dt);
    }
    if (input_strafe_right()) {
        player_movement_strafe(state, config, speed * dt);
    }
    if (input_strafe_left()) {
        player_movement_strafe(state, config, -speed * dt);
    }

    player_movement_crouch(state, config, input_crouch(), dt);
}

void player_movement_move(PlayerState *state, const PlayerConfig *config, const double move_distance) {
    const double new_x = state->position.x + state->direction.x * move_distance;
    const double new_y = state->position.y + state->direction.y * move_distance;

    if (!player_collides_at(config, new_x, state->position.y)) {
        state->position.x = new_x;
    }
    if (!player_collides_at(config, state->position.x, new_y)) {
        state->position.y = new_y;
    }
}

void player_movement_strafe(PlayerState *state, const PlayerConfig *config, const double strafe_distance) {
    const double new_x = state->position.x + state->plane.x * strafe_distance;
    const double new_y = state->position.y + state->plane.y * strafe_distance;

    if (!player_collides_at(config, new_x, state->position.y)) {
        state->position.x = new_x;
    }
    if (!player_collides_at(config, state->position.x, new_y)) {
        state->position.y = new_y;
    }
}

void player_movement_crouch(PlayerState *state, const PlayerConfig *config, const bool should_crouch, const double dt) {
    state->movement.crouch = should_crouch;

    const double target_height = should_crouch ? config->crouch_height : config->walk_height;
    const double change = config->crouch_transition_speed * fmax(dt, 0.0);
    const double difference = target_height - state->height_offset;

    if (fabs(difference) <= change) state->height_offset = target_height;
    else if (difference > 0.0)      state->height_offset += change;
    else                            state->height_offset -= change;

}