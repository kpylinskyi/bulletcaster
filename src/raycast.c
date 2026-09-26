//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include <math.h>

#include "raycast.h"
#include "video.h"
#include "player.h"
#include "map.h"
#include "texture.h"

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

            if ( map_get(map_x, map_y) > 0) hit = true;
        }

        // fisheye-corrected distance

        double perp_wall_dist = side ? side_dist_y - delta_dist_y : side_dist_x - delta_dist_x;

        // line_height, draw_start, draw_end

        const int line_height = perp_wall_dist > 0 ? (int) ( screen_height / perp_wall_dist ) : screen_height;

        int draw_y_start = -line_height / 2 + screen_height / 2;
        if ( draw_y_start < 0) draw_y_start = 0;

        int draw_y_end = line_height / 2 + screen_height / 2;
        if ( draw_y_end >= screen_height ) draw_y_end = screen_height - 1;

        // pick a texture id based on map_get()'s return value
        int texture_id = map_get(map_x, map_y) - 1;

        double wall_x = side == 0 
                        ? pos_y + perp_wall_dist * ray_dir_y 
                        : pos_x + perp_wall_dist * ray_dir_x;

        wall_x -= floor(wall_x);

        int texture_x = (int) ( wall_x * (double) TEXTURE_WIDTH );
        if (side == 0 && ray_dir_x > 0) texture_x = TEXTURE_WIDTH - texture_x - 1;
        if (side == 1 && ray_dir_y < 0) texture_x = TEXTURE_WIDTH - texture_x - 1;

        double step = 1.0 * TEXTURE_HEIGHT / line_height;
        double texture_pos = ( draw_y_start - (double) screen_height / 2 + (double) line_height / 2 ) * step;

        for (int y = draw_y_start; y <= draw_y_end; ++y) {
            int texture_y = (int) texture_pos & (TEXTURE_HEIGHT - 1);
            texture_pos += step;
            uint32_t color = texture_get_wall(texture_id, texture_x, texture_y);

            // make color darker for y-side walls
            if (side) color = ((color & 0xFEFEFE00u) >> 1) | (color & 0x000000FFu);
            
            video_draw_point(x, y, color);
        }
    }

    video_present();
}
