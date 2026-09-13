//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include <math.h>

#include "raycast.h"
#include "video.h"
#include "player.h"
#include "map.h"

bool raycast_init(void) {
    if (!video_init()) return false;

    return true;
}

void raycast_render(void) {
    const double pos_x = player_get_pos_x();
    const double pos_y = player_get_pos_y();
    const double dir_x = player_get_dir_x();
    const double dir_y = player_get_dir_y();
    const double plane_x = player_get_plane_x();
    const double plane_y = player_get_plane_y();

    const int screen_width = video_get_width();
    const int screen_height = video_get_height();

    video_clear();

    for ( int x = 0; x < screen_width; x++ ) {
        // calculate ray position and direction
        const double camera_x = 2.0 * x / (double)screen_width - 1.0;//x-coordinate in camera space
        const double ray_dir_x = dir_x + plane_x * camera_x;
        const double ray_dir_y = dir_y + plane_y * camera_x;

        // which cell the player is standing in
        int map_x = (int) pos_x;
        int map_y = (int) pos_y;

        // distance to cross one cell along each axis

        const double delta_dist_x = ray_dir_x == 0.0 ? 1e30 : fabs(1.0 / ray_dir_x);
        const double delta_dist_y = ray_dir_y == 0.0 ? 1e30 : fabs(1.0 / ray_dir_y);

        // initial setup before stepping

        int step_x;
        int step_y;

        double side_dist_x;
        double side_dist_y;

        if (ray_dir_x < 0.0) {
            step_x = -1;
            side_dist_x = (pos_x - map_x) * delta_dist_x;
        } else {
            step_x = 1;
            side_dist_x = (map_x + 1.0 - pos_x) * delta_dist_x;
        }

        if (ray_dir_y < 0.0) {
            step_y = -1;
            side_dist_y = (pos_y - map_y) * delta_dist_y;
        } else {
            step_y = 1;
            side_dist_y = (map_y + 1.0 - pos_y) * delta_dist_y;
        }

        // DDA loop: step map_x or map_y by step_x/step_y, whichever side_dist is smaller,
        // until map_get(map_x, map_y) != FLOOR

        bool hit = false;
        bool side = false;

        while (!hit)
        {
            if ( side_dist_x < side_dist_y) {
                side_dist_x += delta_dist_x;
                map_x += step_x;
                side = false;
            } else {
                side_dist_y += delta_dist_y;
                map_y += step_y;
                side = true;
            }

            if ( map_get(map_x, map_y) > FLOOR) hit = true;
        }

        // fisheye-corrected distance

        double perp_wall_dist = side ? side_dist_y - delta_dist_y : side_dist_x - delta_dist_x;

        // line_height, draw_start, draw_end

        const int line_height = perp_wall_dist > 0 ? (int) ( screen_height / perp_wall_dist ) : screen_height;

        int y_start = -line_height / 2 + screen_height / 2;
        if ( y_start < 0) y_start = 0;

        int y_end = line_height / 2 + screen_height / 2;
        if ( y_end >= screen_height ) y_end = screen_height - 1;

        // pick a color based on map_get()'s return value

        uint32_t color = 0;

        switch (map_get(map_x, map_y)) {
            case WALL1: color = 0xFF0000FF; break; // Red
            case WALL2: color = 0x00FF00FF; break; // Green
            case WALL3: color = 0x0000FFFF; break; // Blue
            case WALL4: color = 0xFFFF00FF; break; // Yellow
            case WALL5: color = 0xFF00FFFF; break; // Magenta
            default: color = 0; break;
        }

        // make color darker for y-side walls

        if (side) {
            color = ((color & 0xFEFEFE00u) >> 1) | (color & 0x000000FFu);
        }

        // video draw vertical line

        video_draw_vline(x, y_start, y_end, color);
    }

    video_present();
}