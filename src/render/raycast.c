//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include <math.h>
#include <string.h>
#include <stdlib.h>

#include "render/raycast.h"

#include "render/video.h"
#include "render/video_effects.h"
#include "player/player.h"
#include "world/world.h"
#include "core/algutil.h"
#include "core/mathutil.h"
#include "render/texture.h"

typedef struct {
    double pos_x, pos_y;
    double dir_x, dir_y;
    double plane_x, plane_y;
    double pitch;
    double camera_height;
    int screen_width, screen_height;
    double focal_length;
    int horizon_y;
    int sprite_count;
    double* z_buffer;
    int* sprite_order;
    double* sprite_distance;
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
    double projected_height;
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

static RenderContext* get_render_context(void) {
    RenderContext *ctx = malloc(sizeof(RenderContext));
    ctx->pos_x = player_get_pos_x();
    ctx->pos_y = player_get_pos_y();
    ctx->dir_x = player_get_dir_x();
    ctx->dir_y = player_get_dir_y();
    ctx->plane_x = player_get_plane_x();
    ctx->plane_y = player_get_plane_y();
    ctx->pitch = player_get_pitch_offset();
    ctx->camera_height = player_get_height_offset();
    ctx->screen_width = video_get_width();
    ctx->screen_height = video_get_height();
    ctx->focal_length = ctx->screen_width / (2 * hypot(ctx->plane_x, ctx->plane_y));
    ctx->horizon_y = ctx->screen_height / 2
                    + (int) lround(ctx->focal_length * tan(ctx->pitch))
                    + (int) lround(player_get_bob_offset());
    // sprites
    ctx->sprite_count = world_get_sprites_count();
    ctx->z_buffer = (double *) malloc((size_t)ctx->screen_width * sizeof(*ctx->z_buffer));
    ctx->sprite_order = (int *) malloc((size_t)ctx->sprite_count * sizeof(*ctx->sprite_order));
    ctx->sprite_distance = (double *) malloc((size_t)ctx->sprite_count * sizeof(*ctx->sprite_distance));
    return ctx;
}

static void destroy_render_context(RenderContext *ctx) {
    free(ctx->z_buffer);
    free(ctx->sprite_order);
    free(ctx->sprite_distance);
    free(ctx);
}

static Ray calculate_ray(const int x, const RenderContext *ctx) {
    const double camera_x = 2.0 * x / (double)ctx->screen_width - 1.0;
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

        if (world_get_map(map_x, map_y) > 0) hit = true;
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
    hit_info.texture_id = world_get_map(map_x, map_y) - 1; // texture IDs start from 0
    hit_info.texture_x = texture_x;
    hit_info.side = side;
    hit_info.distance = perp_wall_dist;

    return hit_info;
}

static void sort_sprites(const RenderContext *ctx) {
    const double pos_x = ctx->pos_x;
    const double pos_y = ctx->pos_y;

    for (int i = 0; i < ctx->sprite_count; ++i) {
        ctx->sprite_order[i] = i;

        const Sprite sprite = world_get_sprite(i);
        const double dx = pos_x - sprite.x;
        const double dy = pos_y - sprite.y;
        ctx->sprite_distance[i] = dx * dx + dy * dy;
    }

    ALGUTIL_INSERTION_SORT_BY_VALUE(int, double, ctx->sprite_order, ctx->sprite_distance, ctx->sprite_count, ALGUTIL_GREATER);
}

static WallProjection calculate_wall_projection(const WallHit *hit, const RenderContext *ctx) {
    WallProjection proj;
    proj.projected_height = hit->distance > 0
                            ? ctx->focal_length / hit->distance
                            : ctx->screen_height;

    const double wall_top = ctx->horizon_y - (1.0 - ctx->camera_height) * proj.projected_height;
    const double wall_bottom = wall_top + proj.projected_height;

    proj.draw_start = CLAMP((int)wall_top, 0, ctx->screen_height - 1);
    proj.draw_end = CLAMP((int)wall_bottom, 0, ctx->screen_height - 1);

    return proj;
}

static void draw_wall_column(const int screen_x, const RenderContext *ctx,  const WallHit *hit, const WallProjection *proj) {
    const double step = TILE_TEXTURE_HEIGHT / proj->projected_height;
    const double wall_top = ctx->horizon_y - (1.0 - ctx->camera_height) * proj->projected_height;
    double texture_pos = (proj->draw_start - wall_top) * step;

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

static FloorRow calculate_floor_row(const int y, const bool is_ceiling, const RenderContext *ctx, const FloorRays *rays) {
    FloorRow row;

    const double p = (double)y + 0.5 - ctx->horizon_y;
    const double plane_height = is_ceiling ? 1.0 - ctx->camera_height : ctx->camera_height;
    const double pos_z = plane_height * ctx->focal_length;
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

static void raycast_render_wall(const RenderContext * const ctx) {
    for ( int x = 0; x < ctx->screen_width; x++ ) {
        // calculate ray position and direction
        Ray ray = calculate_ray(x, ctx);

        // perform DDA to find wall hit
        WallHit hit = perform_dda(&ray, ctx);

        // z buffer
        ctx->z_buffer[x] = hit.distance;

        // calculate wall projection
        WallProjection proj = calculate_wall_projection(&hit, ctx);

        // draw the wall column
        draw_wall_column(x, ctx, &hit, &proj);
    }
}

static void raycast_render_floor_ceiling(const RenderContext * const ctx) {
    const FloorRays floor_rays = calculate_floor_rays(ctx);

    for (int y = 0; y < ctx->screen_height; ++y) {
        const bool is_ceiling = y < ctx->horizon_y;
        FloorRow floor_row = calculate_floor_row(y, is_ceiling, ctx, &floor_rays);

        for (int x = 0; x < ctx->screen_width; ++x) {
            draw_floor_or_ceiling(x, y, &floor_row, is_ceiling);
        }
    }
}

static void raycast_render_sprite(const RenderContext * const ctx) {
    sort_sprites(ctx);

    for (int i = 0; i < ctx->sprite_count; ++i) {
        const Sprite sprite = world_get_sprite(ctx->sprite_order[i]);

        //translate sprite position to relative to camera
        const double sprite_x = sprite.x - ctx->pos_x;
        const double sprite_y = sprite.y - ctx->pos_y;

        //transform sprite with the inverse camera matrix
        // [ planeX   dirX ] -1                                       [ dirY      -dirX ]
        // [               ]       =  1/(planeX*dirY-dirX*planeY) *   [                 ]
        // [ planeY   dirY ]                                          [ -planeY  planeX ]

        const double inv_det = 1.0 / (ctx->plane_x * ctx->dir_y - ctx->plane_y * ctx->dir_x); //required for correct matrix multiplication
        const double transform_x = inv_det * (ctx->dir_y * sprite_x - ctx->dir_x * sprite_y);
        const double transform_y = inv_det * (-ctx->plane_y * sprite_x + ctx->plane_x * sprite_y); //this is actually the depth inside the screen, that what Z is in 3D
        if (transform_y <= 0.0) continue;

        const int texture_width = texture_get_sprite_width(sprite.texture);
        const int texture_height = texture_get_sprite_height(sprite.texture);
        if (texture_width <= 0 || texture_height <= 0) continue;

        const double world_height = (double) texture_height / TILE_TEXTURE_HEIGHT;
        const double world_width = (double) texture_width / TILE_TEXTURE_WIDTH;

        const double projection_scale = ctx->focal_length / transform_y;
        const double projected_height = world_height * projection_scale;
        const double projected_width = world_width * projection_scale;

        const double screen_x = ctx->screen_width / 2.0 * (1.0 + transform_x / transform_y);

        const double left = screen_x - projected_width / 2.0;
        const double bottom = ctx->horizon_y + ctx->camera_height * projection_scale;
        const double top = bottom - projected_height;

        const double clipped_left = CLAMP(left, 0.0, (double)ctx->screen_width);
        const double clipped_right = CLAMP(left + projected_width, 0.0, (double)ctx->screen_width);
        const double clipped_top = CLAMP(top, 0.0, (double)ctx->screen_height);
        const double clipped_bottom = CLAMP(top + projected_height, 0.0, (double)ctx->screen_height);

        const int draw_x_start = (int)clipped_left;
        const int draw_x_end = (int)clipped_right;
        const int draw_y_start = (int)clipped_top;
        const int draw_y_end = (int)clipped_bottom;

        if (draw_x_start >= draw_x_end || draw_y_start >= draw_y_end) continue;

        for (int stripe = draw_x_start; stripe < draw_x_end; ++stripe) {
            const int tex_x = CLAMP((int)(((stripe - left) / projected_width) * (double)texture_width), 0, texture_width - 1);

            if (transform_y >= ctx->z_buffer[stripe]) continue;

            for (int y = draw_y_start; y < draw_y_end; ++y) {
                const int tex_y = CLAMP((int)(((y - top) / projected_height) * (double)texture_height), 0, texture_height - 1);
                const uint32_t color = texture_get_sprite(sprite.texture, tex_x, tex_y);

                if ((color & 0xFFu) != 0u) {
                    video_draw_point(stripe, y, color);
                }
            }
        }
    }
}

void raycast_render(void) {
    video_clear();

    RenderContext * const context = get_render_context();

    raycast_render_floor_ceiling(context);
    raycast_render_wall(context);
    raycast_render_sprite(context);

    video_effects_apply_roll(player_get_tilt_offset());
    video_effects_apply_shear(player_get_shear_offset());

    video_present();
    destroy_render_context(context);
}