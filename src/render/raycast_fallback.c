#include "render/raycast_fallback.h"

#include <math.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "render/texture.h"
#include "render/texture_internal.h"
#include "render/video.h"
#include "render/video_internal.h"
#include "player/player.h"
#include "world/world.h"
#include "core/algutil.h"
#include "core/mathutil.h"

// the same picture as shaders/columns.frag, world.frag and sprite.frag, one pixel at a time

#define MAX_DDA_STEPS 256

// distance in tiles where the depth view fades to black, must match shaders/camera.glsl
static const double depth_view_range = 24.0;

typedef struct {
    double pos_x, pos_y;
    double dir_x, dir_y;
    double plane_x, plane_y;
    double camera_height;
    int screen_width, screen_height;
    double focal_length;
    int horizon_y;
    Uint32 *pixels;
} RenderContext;

typedef struct {
    int texture_id;
    int texture_x;
    bool side;
    double distance;
} WallHit;

// per column wall distance, for sprite occlusion
static double *z_buffer = NULL;
static int *sprite_order = NULL;
static double *sprite_distance = NULL;
static int sprite_capacity = 0;

static Uint32 alpha_mask = 0;
// each color channel's top six bits, shifted down two: color * 3/4 is color - ((color >> 2) & mask)
static Uint32 quarter_mask = 0;

bool raycast_fallback_init(void) {
    const SDL_PixelFormatDetails *format = SDL_GetPixelFormatDetails(SDL_PIXELFORMAT_RGBA32);
    if (!format) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to query pixel format: %s", SDL_GetError());
        return false;
    }

    alpha_mask = format->Amask;
    quarter_mask = 0x3F3F3F3Fu & ~alpha_mask;

    sprite_capacity = world_get_sprites_count();

    z_buffer = SDL_malloc((size_t) video_get_width() * sizeof(*z_buffer));
    sprite_order = SDL_malloc((size_t) SDL_max(sprite_capacity, 1) * sizeof(*sprite_order));
    sprite_distance = SDL_malloc((size_t) SDL_max(sprite_capacity, 1) * sizeof(*sprite_distance));

    if (!z_buffer || !sprite_order || !sprite_distance) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to allocate CPU raycaster buffers");
        raycast_fallback_teardown();
        return false;
    }

    SDL_Log("Renderer: CPU raycaster");
    return true;
}

void raycast_fallback_teardown(void) {
    SDL_free(z_buffer);
    SDL_free(sprite_order);
    SDL_free(sprite_distance);

    z_buffer = NULL;
    sprite_order = NULL;
    sprite_distance = NULL;
    sprite_capacity = 0;
}

static Uint32 darker(const Uint32 color) {
    return color - ((color >> 2) & quarter_mask);
}

static Uint32 depth_view_color(const double distance) {
    const double brightness = 1.0 - CLAMP(distance / depth_view_range, 0.0, 1.0);
    const Uint8 gray = (Uint8) (brightness * 255.0);
    const Uint8 bytes[4] = { gray, gray, gray, 0xFF };

    Uint32 color;
    memcpy(&color, bytes, sizeof(color));
    return color;
}

static Uint32 tile_texel(const int id, const int x, const int y) {
    const Uint32 *layer = texture_internal_get_tile_pixels() + (size_t) id * TILE_TEXTURE_WIDTH * TILE_TEXTURE_HEIGHT;
    return layer[(y & (TILE_TEXTURE_HEIGHT - 1)) * TILE_TEXTURE_WIDTH + (x & (TILE_TEXTURE_WIDTH - 1))];
}

static Uint32 sprite_texel(const SpriteTextureId id, const int x, const int y) {
    const Uint32 *layer = texture_internal_get_sprite_pixels() + (size_t) id * SPRITE_TEXTURE_MAX_WIDTH * SPRITE_TEXTURE_MAX_HEIGHT;
    return layer[y * SPRITE_TEXTURE_MAX_WIDTH + x];
}

static RenderContext get_render_context(void) {
    RenderContext ctx = {
        .pos_x = player_get_pos_x(),
        .pos_y = player_get_pos_y(),
        .dir_x = player_get_dir_x(),
        .dir_y = player_get_dir_y(),
        .plane_x = player_get_plane_x(),
        .plane_y = player_get_plane_y(),
        .camera_height = player_get_height_offset(),
        .screen_width = video_get_width(),
        .screen_height = video_get_height(),
        .pixels = video_internal_get_scene_pixels()
    };

    ctx.focal_length = ctx.screen_width / (2 * hypot(ctx.plane_x, ctx.plane_y));
    ctx.horizon_y = ctx.screen_height / 2
                  + (int) lround(ctx.focal_length * tan(player_get_pitch_offset()))
                  + (int) lround(player_get_bob_offset());

    return ctx;
}

static WallHit cast_ray(const double ray_x, const double ray_y, const RenderContext *ctx) {
    int map_x = (int) ctx->pos_x;
    int map_y = (int) ctx->pos_y;

    const double delta_dist_x = ray_x == 0.0 ? 1e30 : fabs(1.0 / ray_x);
    const double delta_dist_y = ray_y == 0.0 ? 1e30 : fabs(1.0 / ray_y);

    const int step_x = ray_x < 0.0 ? -1 : 1;
    const int step_y = ray_y < 0.0 ? -1 : 1;
    double side_dist_x = ray_x < 0.0 ? (ctx->pos_x - map_x) * delta_dist_x : (map_x + 1.0 - ctx->pos_x) * delta_dist_x;
    double side_dist_y = ray_y < 0.0 ? (ctx->pos_y - map_y) * delta_dist_y : (map_y + 1.0 - ctx->pos_y) * delta_dist_y;

    bool side = false;
    int tile = 0;

    for (int i = 0; i < MAX_DDA_STEPS && tile == 0; ++i) {
        if (side_dist_x < side_dist_y) {
            side_dist_x += delta_dist_x;
            map_x += step_x;
            side = false;
        } else {
            side_dist_y += delta_dist_y;
            map_y += step_y;
            side = true;
        }

        tile = world_get_map(map_x, map_y);
    }

    const double distance = side ? side_dist_y - delta_dist_y : side_dist_x - delta_dist_x;

    double wall_x = side ? ctx->pos_x + distance * ray_x : ctx->pos_y + distance * ray_y;
    wall_x -= floor(wall_x);

    int texture_x = (int) (wall_x * (double) TILE_TEXTURE_WIDTH);
    if (!side && ray_x > 0.0) texture_x = TILE_TEXTURE_WIDTH - texture_x - 1;
    if (side && ray_y < 0.0) texture_x = TILE_TEXTURE_WIDTH - texture_x - 1;

    return (WallHit) {
        // texture IDs start from 0; a ray that never hits keeps the missing texture
        .texture_id = SDL_max(tile - 1, 0),
        .texture_x = texture_x,
        .side = side,
        .distance = distance
    };
}

static void render_floor_ceiling(const RenderContext *ctx, const TileTextureId ceiling_tile,
                                 const TileTextureId floor_tile, const bool depth_view) {
    // leftmost and rightmost rays, interpolated across each row
    const double left_x = ctx->dir_x - ctx->plane_x;
    const double left_y = ctx->dir_y - ctx->plane_y;
    const double right_x = ctx->dir_x + ctx->plane_x;
    const double right_y = ctx->dir_y + ctx->plane_y;

    for (int y = 0; y < ctx->screen_height; ++y) {
        const bool is_ceiling = y < ctx->horizon_y;
        Uint32 *row_pixels = ctx->pixels + (size_t) y * (size_t) ctx->screen_width;

        const double p = (double) y + 0.5 - ctx->horizon_y;
        const double plane_height = is_ceiling ? 1.0 - ctx->camera_height : ctx->camera_height;
        const double row_distance = plane_height * ctx->focal_length / fabs(p);

        if (depth_view) {
            const Uint32 color = depth_view_color(row_distance);
            for (int x = 0; x < ctx->screen_width; ++x) row_pixels[x] = color;
            continue;
        }

        // stepping along the row avoids a multiplication per pixel
        const double step_x = row_distance * (right_x - left_x) / ctx->screen_width;
        const double step_y = row_distance * (right_y - left_y) / ctx->screen_width;
        double world_x = ctx->pos_x + row_distance * left_x;
        double world_y = ctx->pos_y + row_distance * left_y;

        const int texture_id = is_ceiling ? ceiling_tile : floor_tile;

        for (int x = 0; x < ctx->screen_width; ++x) {
            const int tx = (int) (TILE_TEXTURE_WIDTH * (world_x - floor(world_x)));
            const int ty = (int) (TILE_TEXTURE_HEIGHT * (world_y - floor(world_y)));
            world_x += step_x;
            world_y += step_y;

            row_pixels[x] = darker(tile_texel(texture_id, tx, ty));
        }
    }
}

static void render_walls(const RenderContext *ctx, const bool depth_view) {
    for (int x = 0; x < ctx->screen_width; ++x) {
        const double camera_x = 2.0 * x / (double) ctx->screen_width - 1.0;
        const WallHit hit = cast_ray(ctx->dir_x + ctx->plane_x * camera_x, ctx->dir_y + ctx->plane_y * camera_x, ctx);

        z_buffer[x] = hit.distance;

        const double projected_height = hit.distance > 0.0 ? ctx->focal_length / hit.distance : ctx->screen_height;
        const double wall_top = ctx->horizon_y - (1.0 - ctx->camera_height) * projected_height;
        const int draw_start = CLAMP((int) wall_top, 0, ctx->screen_height - 1);
        const int draw_end = CLAMP((int) (wall_top + projected_height), 0, ctx->screen_height - 1);

        const double step = TILE_TEXTURE_HEIGHT / projected_height;
        const Uint32 depth_color = depth_view_color(hit.distance);

        for (int y = draw_start; y <= draw_end; ++y) {
            Uint32 color = depth_color;

            if (!depth_view) {
                color = tile_texel(hit.texture_id, hit.texture_x, (int) ((y - wall_top) * step));

                // make color darker for y-side walls
                if (hit.side) color = darker(color);
            }

            ctx->pixels[(size_t) y * (size_t) ctx->screen_width + (size_t) x] = color;
        }
    }
}

static void sort_sprites(const RenderContext *ctx) {
    for (int i = 0; i < sprite_capacity; ++i) {
        sprite_order[i] = i;

        const Sprite sprite = world_get_sprite(i);
        const double dx = ctx->pos_x - sprite.x;
        const double dy = ctx->pos_y - sprite.y;
        sprite_distance[i] = dx * dx + dy * dy;
    }

    // far to near, so nearer sprites draw over farther ones
    ALGUTIL_INSERTION_SORT_BY_VALUE(int, double, sprite_order, sprite_distance, sprite_capacity, ALGUTIL_GREATER);
}

static void render_sprites(const RenderContext *ctx, const bool depth_view) {
    sort_sprites(ctx);

    for (int i = 0; i < sprite_capacity; ++i) {
        const Sprite sprite = world_get_sprite(sprite_order[i]);

        // translate sprite position to relative to camera
        const double sprite_x = sprite.x - ctx->pos_x;
        const double sprite_y = sprite.y - ctx->pos_y;

        // transform sprite with the inverse camera matrix
        // [ planeX   dirX ] -1                                       [ dirY      -dirX ]
        // [               ]       =  1/(planeX*dirY-dirX*planeY) *   [                 ]
        // [ planeY   dirY ]                                          [ -planeY  planeX ]
        const double inv_det = 1.0 / (ctx->plane_x * ctx->dir_y - ctx->plane_y * ctx->dir_x);
        const double transform_x = inv_det * (ctx->dir_y * sprite_x - ctx->dir_x * sprite_y);
        const double transform_y = inv_det * (-ctx->plane_y * sprite_x + ctx->plane_x * sprite_y); // depth inside the screen
        if (transform_y <= 0.0) continue;

        const int texture_width = texture_get_sprite_width(sprite.texture);
        const int texture_height = texture_get_sprite_height(sprite.texture);
        if (texture_width <= 0 || texture_height <= 0) continue;

        const double projection_scale = ctx->focal_length / transform_y;
        const double projected_width = (double) texture_width / TILE_TEXTURE_WIDTH * projection_scale;
        const double projected_height = (double) texture_height / TILE_TEXTURE_HEIGHT * projection_scale;

        const double screen_x = ctx->screen_width / 2.0 * (1.0 + transform_x / transform_y);
        const double left = screen_x - projected_width / 2.0;
        const double bottom = ctx->horizon_y + ctx->camera_height * projection_scale;
        const double top = bottom - projected_height;

        const int draw_x_start = (int) CLAMP(left, 0.0, (double) ctx->screen_width);
        const int draw_x_end = (int) CLAMP(left + projected_width, 0.0, (double) ctx->screen_width);
        const int draw_y_start = (int) CLAMP(top, 0.0, (double) ctx->screen_height);
        const int draw_y_end = (int) CLAMP(bottom, 0.0, (double) ctx->screen_height);

        const Uint32 depth_color = depth_view_color(transform_y);

        for (int x = draw_x_start; x < draw_x_end; ++x) {
            // occluded by the wall in this column
            if (transform_y >= z_buffer[x]) continue;

            const int tex_x = CLAMP((int) ((x - left) / projected_width * texture_width), 0, texture_width - 1);

            for (int y = draw_y_start; y < draw_y_end; ++y) {
                const int tex_y = CLAMP((int) ((y - top) / projected_height * texture_height), 0, texture_height - 1);
                const Uint32 color = sprite_texel(sprite.texture, tex_x, tex_y);

                // fully transparent texels are holes in the sprite
                if ((color & alpha_mask) == 0) continue;

                ctx->pixels[(size_t) y * (size_t) ctx->screen_width + (size_t) x] = depth_view ? depth_color : color;
            }
        }
    }
}

void raycast_fallback_render(const TileTextureId ceiling_tile, const TileTextureId floor_tile, const bool depth_view) {
    const RenderContext ctx = get_render_context();
    if (!ctx.pixels || !z_buffer) return;

    render_floor_ceiling(&ctx, ceiling_tile, floor_tile, depth_view);
    render_walls(&ctx, depth_view);
    render_sprites(&ctx, depth_view);
}
