//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#include "player/player_internal.h"

#include <math.h>

#include "audio/audio_effects_footstep.h"
#include "core/mathutil.h"
#include "core/rand.h"
#include "input/input.h"

void player_view_update(PlayerState *state, const PlayerConfig *config, const double previous_x, const double previous_y, const double dt) {
    if (input_rotate_right()) {
        player_view_rotate(state, -config->rot_speed * dt);
    }
    if (input_rotate_left()) {
        player_view_rotate(state, config->rot_speed * dt);
    }

    player_view_look(state, config, input_get_mouse_delta_x(), input_get_mouse_delta_y());
    player_view_bob(state, config, previous_x, previous_y, dt);
}

void player_view_rotate(PlayerState *state, const double rot_speed) {
    const double rot_cos = cos(rot_speed);
    const double rot_sin = sin(rot_speed);

    const double new_dir_x = state->direction.x * rot_cos - state->direction.y * rot_sin;
    const double new_dir_y = state->direction.x * rot_sin + state->direction.y * rot_cos;
    const double new_plane_x = state->plane.x * rot_cos - state->plane.y * rot_sin;
    const double new_plane_y = state->plane.x * rot_sin + state->plane.y * rot_cos;

    state->direction.x = new_dir_x;
    state->direction.y = new_dir_y;
    state->plane.x = new_plane_x;
    state->plane.y = new_plane_y;
}

void player_view_look(PlayerState *state, const PlayerConfig *config, const float x_offset, const float y_offset) {
    player_view_rotate(state, x_offset * config->mouse_sensitivity);
    state->pitch_offset += y_offset * config->mouse_sensitivity;
    state->pitch_offset = CLAMP(state->pitch_offset, -config->pitch_max, config->pitch_max);

    input_reset_mouse_deltas();
}

void player_view_bob(PlayerState *state, const PlayerConfig *config, const double previous_x, const double previous_y, const double dt) {
    const double distance_moved = hypot(
        state->position.x - previous_x,
        state->position.y - previous_y
    );

    if (distance_moved > 0.0) {
        const double previous_bob_phase = state->movement.bob_phase;
        state->movement.bob_phase += distance_moved * TAU / config->bob_stride_length;

        if (floor(state->movement.bob_phase / TAU) > floor(previous_bob_phase / TAU)) {
            audio_play_footstep(FOOTSTEP_CONCRETE);
        }

        const double bob_amplitude = input_run()
            ? config->bob_amplitude_max
            : RAND_RANGE(config->bob_amplitude_min, config->bob_amplitude_max);
        const double tilt_amplitude = input_run()
            ? config->tilt_amplitude_max
            : RAND_RANGE(config->tilt_amplitude_min, config->tilt_amplitude_max);
        const double shear_amplitude = input_run()
            ? config->shear_amplitude_max
            : RAND_RANGE(config->shear_amplitude_min, config->shear_amplitude_max);

        state->movement.bob_offset = sin(state->movement.bob_phase) * bob_amplitude;
        state->movement.tilt_offset = cos(state->movement.bob_phase) * tilt_amplitude;
        state->movement.shear_offset = cos(state->movement.bob_phase) * shear_amplitude;
    } else {
        state->movement.idle_phase += TAU * dt / 4.0;
        state->movement.bob_offset = sin(state->movement.idle_phase) * config->idle_amplitude;
    }
}
