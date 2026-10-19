#version 450
#extension GL_GOOGLE_include_directive : require

// Walls, floor and ceiling. Every pixel casts its column's ray through the map
// (the same DDA the CPU renderer used) and writes the wall distance as depth,
// so sprites get the per-column occlusion the old z-buffer gave them.

#define CAMERA_SET 3
#include "camera.glsl"

#define TILE_SIZE 64
#define TILE_MASK (TILE_SIZE - 1)
#define MAX_DDA_STEPS 256

layout(set = 2, binding = 0) uniform sampler2D world_map; // R8_UNORM, value / 255
layout(set = 2, binding = 1) uniform sampler2DArray tile_textures;

layout(location = 0) out vec4 out_color;

struct WallHit {
    int texture_layer;
    int texture_x;
    bool side;
    float distance;
};

int map_at(ivec2 cell) {
    if (any(lessThan(cell, ivec2(0))) || any(greaterThanEqual(cell, MAP_SIZE))) {
        return 1;
    }

    return int(texelFetch(world_map, cell, 0).r * 255.0 + 0.5);
}

WallHit cast_ray(vec2 pos, vec2 ray) {
    ivec2 map = ivec2(pos);

    vec2 delta_dist = vec2(
        ray.x == 0.0 ? 1e30 : abs(1.0 / ray.x),
        ray.y == 0.0 ? 1e30 : abs(1.0 / ray.y)
    );

    ivec2 step_dir = ivec2(ray.x < 0.0 ? -1 : 1, ray.y < 0.0 ? -1 : 1);
    vec2 side_dist = vec2(
        ray.x < 0.0 ? (pos.x - float(map.x)) * delta_dist.x : (float(map.x) + 1.0 - pos.x) * delta_dist.x,
        ray.y < 0.0 ? (pos.y - float(map.y)) * delta_dist.y : (float(map.y) + 1.0 - pos.y) * delta_dist.y
    );

    bool side = false;
    int tile = 0;

    for (int i = 0; i < MAX_DDA_STEPS && tile == 0; ++i) {
        if (side_dist.x < side_dist.y) {
            side_dist.x += delta_dist.x;
            map.x += step_dir.x;
            side = false;
        } else {
            side_dist.y += delta_dist.y;
            map.y += step_dir.y;
            side = true;
        }

        tile = map_at(map);
    }

    float distance = side ? side_dist.y - delta_dist.y : side_dist.x - delta_dist.x;

    float wall_x = side ? pos.x + distance * ray.x : pos.y + distance * ray.y;
    wall_x -= floor(wall_x);

    int texture_x = int(wall_x * float(TILE_SIZE));
    if (!side && ray.x > 0.0) texture_x = TILE_SIZE - texture_x - 1;
    if (side && ray.y < 0.0) texture_x = TILE_SIZE - texture_x - 1;

    WallHit hit;
    hit.texture_layer = tile - 1; // texture IDs start from 0
    hit.texture_x = texture_x;
    hit.side = side;
    hit.distance = distance;
    return hit;
}

vec4 tile_texel(int layer, int x, int y) {
    return texelFetch(tile_textures, ivec3(x & TILE_MASK, y & TILE_MASK, layer), 0);
}

vec4 darker(vec4 color) {
    return vec4(color.rgb * 0.75, color.a);
}

void main() {
    vec2 pixel = floor(gl_FragCoord.xy);
    int y = int(pixel.y);
    int screen_height = int(SCREEN_SIZE.y);

    float camera_x = 2.0 * pixel.x / SCREEN_SIZE.x - 1.0;
    vec2 ray = CAMERA_DIR + CAMERA_PLANE * camera_x;

    WallHit hit = cast_ray(CAMERA_POS, ray);

    float projected_height = hit.distance > 0.0 ? FOCAL_LENGTH / hit.distance : SCREEN_SIZE.y;
    float wall_top = HORIZON_Y - (1.0 - CAMERA_HEIGHT) * projected_height;
    float wall_bottom = wall_top + projected_height;

    int draw_start = clamp(int(wall_top), 0, screen_height - 1);
    int draw_end = clamp(int(wall_bottom), 0, screen_height - 1);

    vec4 color;

    if (y >= draw_start && y <= draw_end) {
        float texture_step = float(TILE_SIZE) / projected_height;
        int texture_y = int((float(y) - wall_top) * texture_step);

        color = tile_texel(hit.texture_layer, hit.texture_x, texture_y);

        // make color darker for y-side walls
        if (hit.side) color = darker(color);
    } else {
        bool is_ceiling = y < int(HORIZON_Y);

        float p = float(y) + 0.5 - HORIZON_Y;
        float plane_height = is_ceiling ? 1.0 - CAMERA_HEIGHT : CAMERA_HEIGHT;
        float row_distance = plane_height * FOCAL_LENGTH / abs(p);

        // leftmost and rightmost rays, interpolated across the row
        vec2 ray_left = CAMERA_DIR - CAMERA_PLANE;
        vec2 ray_right = CAMERA_DIR + CAMERA_PLANE;
        vec2 world = CAMERA_POS + row_distance * mix(ray_left, ray_right, pixel.x / SCREEN_SIZE.x);

        ivec2 texel = ivec2(float(TILE_SIZE) * fract(world));
        color = darker(tile_texel(is_ceiling ? CEILING_TILE : FLOOR_TILE, texel.x, texel.y));
    }

    out_color = vec4(color.rgb, 1.0);
    gl_FragDepth = clamp(hit.distance / DEPTH_FAR, 0.0, 1.0);
}
