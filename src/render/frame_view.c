//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#include "render/frame_view.h"

#include <math.h>

#include "player/player.h"
#include "render/video.h"

FrameView frame_view_build(void) {
    const double plane_x = player_get_plane_x();
    const double plane_y = player_get_plane_y();
    const int width = video_get_width();
    const int height = video_get_height();
    const double focal_length = width / (2.0 * hypot(plane_x, plane_y));
    const double horizon_y = (double) height / 2 +
                             (double) lround(focal_length * tan(player_get_pitch_offset())) +
                             (double) lround(player_get_bob_offset());

    return (FrameView) {
        .pos_x = player_get_pos_x(),
        .pos_y = player_get_pos_y(),
        .dir_x = player_get_dir_x(),
        .dir_y = player_get_dir_y(),
        .plane_x = plane_x,
        .plane_y = plane_y,
        .camera_height = player_get_height_offset(),
        .focal_length = focal_length,
        .horizon_y = horizon_y,
        .roll = player_get_tilt_offset(),
        .shear = player_get_shear_offset(),
        .width = width,
        .height = height
    };
}