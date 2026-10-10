//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include <math.h>

#include "render/raycast.h"
#include "render/video.h"
#include "render/video_effects.h"
#include "player/player.h"
#include "world/map.h"
#include "core/mathutil.h"
#include "render/texture.h"

typedef struct {
    double pos_x, pos_y;
    double dir_x, dir_y;
    double plane_x, plane_y;
    double pitch;
    int screen_width, screen_height;
    double focal_length;
    int horizon_y;
} RenderContext;

typedef struct {
    double dir_x, dir_y;
} Ray;

typedef struct {
    double left_x, left_y;
    double right_x, right_y;
} FloorRays;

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

typedef struct {
    double step_x, step_y;
    double world_x, world_y;
} FloorRow;

static uint32_t get_darker_color(uint32_t color) {
    const uint8_t r = (uint8_t)((color >> 24) & 0xFF);
    const uint8_t g = (uint8_t)((color >> 16) & 0xFF);
    const uint8_t b = (uint8_t)((color >> 8) & 0xFF);
    const uint8_t a = (uint8_t)(color & 0xFF);

    return (r * 3u / 4u << 24) |
           (g * 3u / 4u << 16) |
           (b * 3u / 4u << 8)  |
           (uint32_t)a;
}

static RenderContext get_render_context(void) {
    RenderContext ctx;
    ctx.pos_x = player_get_pos_x();
    ctx.pos_y = player_get_pos_y();
    ctx.dir_x = player_get_dir_x();
    ctx.dir_y = player_get_dir_y();
    ctx.plane_x = player_get_plane_x();
    ctx.plane_y = player_get_plane_y();
    ctx.pitch = player_get_pitch_offset();
    ctx.screen_width = video_get_width();
    ctx.screen_height = video_get_height();
    ctx.focal_length = ctx.screen_width / (2 * hypot(ctx.plane_x, ctx.plane_y));
    ctx.horizon_y = ctx.screen_height / 2
                    + (int) lround(ctx.focal_length * tan(ctx.pitch))
                    + (int) lround(player_get_bob_offset());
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

    const double perp_wall_dist = side ? side_dist_y - delta_dist_y : side_dist_x - delta_dist_x;

    double wall_x = side == 0
                    ? ctx->pos_y + perp_wall_dist * ray->dir_y
                    : ctx->pos_x + perp_wall_dist * ray->dir_x;

    wall_x -= floor(wall_x);

    int texture_x = (int)(wall_x * (double)TILE_TEXTURE_WIDTH);
    if (side == 0 && ray->dir_x > 0) texture_x = TILE_TEXTURE_WIDTH - texture_x - 1;
    if (side == 1 && ray->dir_y < 0) texture_x = TILE_TEXTURE_WIDTH - texture_x - 1;

    WallHit hit_info;
    hit_info.map_x = map_x;
    hit_info.map_y = map_y;
    hit_info.texture_id = map_get(map_x, map_y) - 1; // texture IDs start from 0
    hit_info.texture_x = texture_x;
    hit_info.side = side;
    hit_info.distance = perp_wall_dist;

    return hit_info;
}

static WallProjection calculate_wall_projection(const WallHit *hit, const RenderContext *ctx) {
    WallProjection proj;
    proj.line_height = hit->distance > 0 ? (int)(ctx->screen_height / hit->distance) : ctx->screen_height;

    const int draw_start = -proj.line_height / 2 + ctx->horizon_y;
    const int draw_end = proj.line_height / 2 + ctx->horizon_y;

    proj.draw_start = CLAMP(draw_start, 0, ctx->screen_height - 1);
    proj.draw_end = CLAMP(draw_end, 0, ctx->screen_height - 1);

    return proj;
}

static void draw_wall_column(const int screen_x, const RenderContext *ctx,  const WallHit *hit, const WallProjection *proj) {
    const double step = 1.0 * TILE_TEXTURE_HEIGHT / proj->line_height;
    double texture_pos = (proj->draw_start - (double)ctx->horizon_y + (double)proj->line_height / 2) * step;

    for (int y = proj->draw_start; y <= proj->draw_end; ++y) {
        const int texture_y = (int)texture_pos & (TILE_TEXTURE_HEIGHT - 1);
        texture_pos += step;
        uint32_t color = texture_get_tile( (TileTextureId) hit->texture_id, hit->texture_x, texture_y);

        // make color darker for y-side walls
        if (hit->side) color = get_darker_color(color);

        video_draw_point(screen_x, y, color);
    }
}

static FloorRays calculate_floor_rays(const RenderContext *ctx) {
    FloorRays rays;

    // rayDir for leftmost ray (x = 0) and rightmost ray (x = w)
    rays.left_x = ctx->dir_x - ctx->plane_x;
    rays.left_y = ctx->dir_y - ctx->plane_y;
    rays.right_x = ctx->dir_x + ctx->plane_x;
    rays.right_y = ctx->dir_y + ctx->plane_y;

    return rays;
}

static FloorRow calculate_floor_row(int y, const RenderContext *ctx, const FloorRays *rays) {
    FloorRow row;

    const double p = (double)y + 0.5 - ctx->horizon_y;

    // vertical position of the camera
    const double pos_z = 0.5 * ctx->screen_height;

    // Horizontal distance from the camera to the floor for the current row.
    // 0.5 is the z position exactly in the middle between floor and ceiling.
    const double row_distance = pos_z / fabs(p);

    // calculate the real world step vector we have to add for each x (parallel to camera plane)
    // adding step by step avoids multiplications with a weight in the inner loop
    row.step_x = row_distance * (rays->right_x - rays->left_x) / ctx->screen_width;
    row.step_y = row_distance * (rays->right_y - rays->left_y) / ctx->screen_width;

    // real world coordinates of the leftmost column. This will be updated as we step to the right.
    row.world_x = ctx->pos_x + row_distance * rays->left_x;
    row.world_y = ctx->pos_y + row_distance * rays->left_y;

    return row;
}

static void draw_floor_or_ceiling(int x, int y, FloorRow *row, const bool is_ceiling) {
    // the cell coord is simply got from the integer parts of floorX and floorY
    const int cell_x = (int) floor(row->world_x);
    const int cell_y = (int) floor(row->world_y);

    // get the texture coordinate from the fractional part
    const int tx = (int)(TILE_TEXTURE_WIDTH * (row->world_x - cell_x)) & (TILE_TEXTURE_WIDTH - 1);
    const int ty = (int)(TILE_TEXTURE_HEIGHT * (row->world_y - cell_y)) & (TILE_TEXTURE_HEIGHT - 1);

    row->world_x += row->step_x;
    row->world_y += row->step_y;

    // choose texture and draw the pixel
    const int texture_id = is_ceiling ? TILE_BLUE_BRICK_LIGHT : TILE_ROCK_DARK;
    uint32_t color = texture_get_tile( (TileTextureId) texture_id, tx, ty);
    color = get_darker_color(color);
    video_draw_point(x, y, color);
}

static void raycast_render_wall(void) {
    RenderContext context = get_render_context();

    for ( int x = 0; x < context.screen_width; x++ ) {
        // calculate ray position and direction
        Ray ray = calculate_ray(x, &context);

        // perform DDA to find wall hit
        WallHit hit = perform_dda(&ray, &context);

        // calculate wall projection
        WallProjection proj = calculate_wall_projection(&hit, &context);

        // draw the wall column
        draw_wall_column(x, &context, &hit, &proj);
    }
}

static void raycast_render_floor_ceiling(void) {
    const RenderContext context = get_render_context();
    const FloorRays floor_rays = calculate_floor_rays(&context);

    for (int y = 0; y < context.screen_height; ++y) {
        FloorRow floor_row = calculate_floor_row(y, &context, &floor_rays);

        for (int x = 0; x < context.screen_width; ++x) {
            draw_floor_or_ceiling(x, y, &floor_row, y < context.horizon_y);
        }
    }
}

static void raycast_render_sprite(void) {
    
}

void raycast_render(void) {
    video_clear();

    raycast_render_floor_ceiling();
    raycast_render_wall();

    video_effects_apply_roll(player_get_tilt_offset());
    video_effects_apply_shear(player_get_shear_offset());

    video_present();
}