//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include <math.h>

#include "raycast.h"
#include "video.h"
#include "player.h"
#include "map.h"

#include "texture.h"

typedef struct {
    double pos_x, pos_y;
    double dir_x, dir_y;
    double plane_x, plane_y;
    int screen_width, screen_height;
} RenderContext;

typedef struct {
    double dir_x, dir_y;
} Ray;

typedef struct {
    int map_x, map_y;
    int texture_id;
    int texture_x;
    bool side;
    double distance;
} WallHit;

typedef struct {
    int line_height;
    int draw_start, draw_end;
} WallProjection;

static RenderContext get_render_context(void) {
    RenderContext ctx;
    ctx.pos_x = player_get_pos_x();
    ctx.pos_y = player_get_pos_y();
    ctx.dir_x = player_get_dir_x();
    ctx.dir_y = player_get_dir_y();
    ctx.plane_x = player_get_plane_x();
    ctx.plane_y = player_get_plane_y();
    ctx.screen_width = video_get_width();
    ctx.screen_height = video_get_height();
    return ctx;
}

static Ray calculate_ray(int x, const RenderContext *ctx) {
    double camera_x = 2.0 * x / (double)ctx->screen_width - 1.0;
    Ray ray;
    ray.dir_x = ctx->dir_x + ctx->plane_x * camera_x;
    ray.dir_y = ctx->dir_y + ctx->plane_y * camera_x;
    return ray;
}

static WallHit perform_dda(const Ray *ray, const RenderContext *ctx) {
    int map_x = (int) ctx->pos_x;
    int map_y = (int) ctx->pos_y;

    const double delta_dist_x = ray->dir_x == 0.0 ? 1e30 : fabs(1.0 / ray->dir_x);
    const double delta_dist_y = ray->dir_y == 0.0 ? 1e30 : fabs(1.0 / ray->dir_y);

    int step_x, step_y;
    double side_dist_x, side_dist_y;

    if (ray->dir_x < 0.0) {
        step_x = -1;
        side_dist_x = (ctx->pos_x - map_x) * delta_dist_x;
    } else {
        step_x = 1;
        side_dist_x = (map_x + 1.0 - ctx->pos_x) * delta_dist_x;
    }

    if (ray->dir_y < 0.0) {
        step_y = -1;
        side_dist_y = (ctx->pos_y - map_y) * delta_dist_y;
    } else {
        step_y = 1;
        side_dist_y = (map_y + 1.0 - ctx->pos_y) * delta_dist_y;
    }

    bool hit = false;
    bool side = false;

    while (!hit) {
        if (side_dist_x < side_dist_y) {
            side_dist_x += delta_dist_x;
            map_x += step_x;
            side = false;
        } else {
            side_dist_y += delta_dist_y;
            map_y += step_y;
            side = true;
        }

        if (map_get(map_x, map_y) > 0) hit = true;
    }

    double perp_wall_dist = side ? side_dist_y - delta_dist_y : side_dist_x - delta_dist_x;

    WallHit hit_info;
    hit_info.map_x = map_x;
    hit_info.map_y = map_y;
    hit_info.texture_id = map_get(map_x, map_y) - 1; // texture IDs start from 0
    hit_info.side = side;
    hit_info.distance = perp_wall_dist;

    return hit_info;
}

static WallProjection calculate_wall_projection(const WallHit *hit, const RenderContext *ctx) {
    WallProjection proj;
    proj.line_height = hit->distance > 0 ? (int)(ctx->screen_height / hit->distance) : ctx->screen_height;

    proj.draw_start = -proj.line_height / 2 + ctx->screen_height / 2;
    if (proj.draw_start < 0) proj.draw_start = 0;

    proj.draw_end = proj.line_height / 2 + ctx->screen_height / 2;
    if (proj.draw_end >= ctx->screen_height) proj.draw_end = ctx->screen_height - 1;

    return proj;
}

static void draw_wall_column(const RenderContext *ctx, int screen_x, Ray ray, WallHit hit, WallProjection proj) {
    double wall_x = hit.side == 0 
                    ? ctx->pos_y + hit.distance * ray.dir_y 
                    : ctx->pos_x + hit.distance * ray.dir_x;

    wall_x -= floor(wall_x);

    int texture_x = (int)(wall_x * (double)TEXTURE_WIDTH);
    if (hit.side == 0 && ray.dir_x > 0) texture_x = TEXTURE_WIDTH - texture_x - 1;
    if (hit.side == 1 && ray.dir_y < 0) texture_x = TEXTURE_WIDTH - texture_x - 1;

    double step = 1.0 * TEXTURE_HEIGHT / proj.line_height;
    double texture_pos = (proj.draw_start - (double)ctx->screen_height / 2 + (double)proj.line_height / 2) * step;

    for (int y = proj.draw_start; y <= proj.draw_end; ++y) {
        int texture_y = (int)texture_pos & (TEXTURE_HEIGHT - 1);
        texture_pos += step;
        uint32_t color = texture_get_wall(hit.texture_id, texture_x, texture_y);

        // make color darker for y-side walls
        if (hit.side) color = ((color & 0xFEFEFE00u) >> 1) | (color & 0x000000FFu);
        
        video_draw_point(screen_x, y, color);
    }
}

void raycast_render_wall(void) {
    RenderContext context = get_render_context();

    video_clear();

    for ( int x = 0; x < context.screen_width; x++ ) {
        // calculate ray position and direction
        Ray ray = calculate_ray(x, &context);

        // perform DDA to find wall hit
        WallHit hit = perform_dda(&ray, &context);

        // calculate wall projection
        WallProjection proj = calculate_wall_projection(&hit, &context);

        // draw the wall column
        draw_wall_column(&context, x, ray, hit, proj);
    }

    video_present();
}

void raycast_render_floor_ceiling(void) {
    
}