#version 450
#extension GL_GOOGLE_include_directive : require

// Wall ray cast, once per screen column. Drawn into a SCREEN_WIDTH x 1 target
// so shaders/world.frag can look the hit up instead of every pixel in the
// column repeating the same DDA.

#define CAMERA_SET 3
#include "camera.glsl"

#define TILE_SIZE 64
#define MAX_DDA_STEPS 256

layout(set = 2, binding = 0) uniform sampler2D world_map; // R8_UNORM, value / 255

// x: distance, y: texture layer, z: texture column, w: 1 for y-side walls
layout(location = 0) out vec4 out_hit;

int map_at(ivec2 cell) {
    if (any(lessThan(cell, ivec2(0))) || any(greaterThanEqual(cell, MAP_SIZE))) {
        return 1;
    }

    return int(texelFetch(world_map, cell, 0).r * 255.0 + 0.5);
}

void main() {
    float camera_x = 2.0 * floor(gl_FragCoord.x) / SCREEN_SIZE.x - 1.0;
    vec2 ray = CAMERA_DIR + CAMERA_PLANE * camera_x;
    vec2 pos = CAMERA_POS;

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

    // texture IDs start from 0
    out_hit = vec4(distance, float(tile - 1), float(texture_x), side ? 1.0 : 0.0);
}
