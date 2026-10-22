#version 450
#extension GL_GOOGLE_include_directive : require

// Walls, floor and ceiling. Each pixel reads its column's wall hit from the
// column pass (shaders/columns.frag) and writes the wall distance as depth,
// so sprites get the per-column occlusion the old z-buffer gave them.

#define CAMERA_SET 3
#include "camera.glsl"

#define TILE_SIZE 64
#define TILE_MASK (TILE_SIZE - 1)

layout(set = 2, binding = 0) uniform sampler2D column_hits; // see out_hit in shaders/columns.frag
layout(set = 2, binding = 1) uniform sampler2DArray tile_textures;

layout(location = 0) out vec4 out_color;

struct WallHit {
    int texture_layer;
    int texture_x;
    bool side;
    float distance;
};

WallHit column_hit(int x) {
    vec4 data = texelFetch(column_hits, ivec2(x, 0), 0);

    WallHit hit;
    hit.distance = data.x;
    hit.texture_layer = int(data.y);
    hit.texture_x = int(data.z);
    hit.side = data.w > 0.5;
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

    WallHit hit = column_hit(int(pixel.x));

    float projected_height = hit.distance > 0.0 ? FOCAL_LENGTH / hit.distance : SCREEN_SIZE.y;
    float wall_top = HORIZON_Y - (1.0 - CAMERA_HEIGHT) * projected_height;
    float wall_bottom = wall_top + projected_height;

    int draw_start = clamp(int(wall_top), 0, screen_height - 1);
    int draw_end = clamp(int(wall_bottom), 0, screen_height - 1);

    vec4 color;
    // distance to whatever this pixel shows, for the depth view
    float surface_distance = hit.distance;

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
        surface_distance = row_distance;
    }

    out_color = DEPTH_VIEW ? vec4(depth_view_color(surface_distance), 1.0) : vec4(color.rgb, 1.0);
    gl_FragDepth = clamp(hit.distance / DEPTH_FAR, 0.0, 1.0);
}
