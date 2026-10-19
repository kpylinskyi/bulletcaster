#version 450
#extension GL_GOOGLE_include_directive : require

// One instance per sprite, six vertices per instance. Projects the sprite
// billboard into screen space with the inverse camera matrix.

#define CAMERA_SET 1
#include "camera.glsl"

// Must match SpriteInstance in src/render/raycast.c (std430).
struct SpriteInstance {
    vec4 world;   // xy: position, zw: size in world units
    vec4 texture; // xy: size in texels, z: texture layer
};

layout(std430, set = 0, binding = 0) readonly buffer Sprites {
    SpriteInstance sprites[];
};

layout(location = 0) out vec2 out_uv;
layout(location = 1) flat out vec3 out_texture;

void main() {
    const vec2 corners[6] = vec2[](
        vec2(0.0, 0.0), vec2(1.0, 0.0), vec2(0.0, 1.0),
        vec2(1.0, 0.0), vec2(1.0, 1.0), vec2(0.0, 1.0)
    );

    SpriteInstance sprite = sprites[gl_InstanceIndex];
    vec2 corner = corners[gl_VertexIndex];

    out_uv = corner;
    out_texture = sprite.texture.xyz;

    // translate sprite position to relative to camera
    vec2 relative = sprite.world.xy - CAMERA_POS;

    // transform sprite with the inverse camera matrix
    // [ planeX   dirX ] -1                                       [ dirY      -dirX ]
    // [               ]       =  1/(planeX*dirY-dirX*planeY) *   [                 ]
    // [ planeY   dirY ]                                          [ -planeY  planeX ]
    float inv_det = 1.0 / (CAMERA_PLANE.x * CAMERA_DIR.y - CAMERA_PLANE.y * CAMERA_DIR.x);
    float transform_x = inv_det * (CAMERA_DIR.y * relative.x - CAMERA_DIR.x * relative.y);
    float transform_y = inv_det * (-CAMERA_PLANE.y * relative.x + CAMERA_PLANE.x * relative.y); // depth inside the screen

    if (transform_y <= 0.0) {
        // behind the camera: collapse to a zero-area triangle
        gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
        return;
    }

    float projection_scale = FOCAL_LENGTH / transform_y;
    vec2 projected_size = sprite.world.zw * projection_scale;

    float screen_x = SCREEN_SIZE.x / 2.0 * (1.0 + transform_x / transform_y);
    float left = screen_x - projected_size.x / 2.0;
    float bottom = HORIZON_Y + CAMERA_HEIGHT * projection_scale;
    float top = bottom - projected_size.y;

    vec2 pixel = vec2(left, top) + corner * projected_size;

    gl_Position = vec4(
        pixel.x / SCREEN_SIZE.x * 2.0 - 1.0,
        1.0 - pixel.y / SCREEN_SIZE.y * 2.0,
        clamp(transform_y / DEPTH_FAR, 0.0, 1.0),
        1.0
    );
}
