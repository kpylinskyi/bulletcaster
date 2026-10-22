#version 450
#extension GL_GOOGLE_include_directive : require

#define CAMERA_SET 3
#include "camera.glsl"

layout(set = 2, binding = 0) uniform sampler2DArray sprite_textures;

layout(location = 0) in vec2 in_uv;
layout(location = 1) flat in vec3 in_texture;

layout(location = 0) out vec4 out_color;

void main() {
    ivec2 size = ivec2(in_texture.xy);
    ivec2 texel = clamp(ivec2(in_uv * in_texture.xy), ivec2(0), size - 1);

    vec4 color = texelFetch(sprite_textures, ivec3(texel, int(in_texture.z)), 0);

    // fully transparent texels are holes in the sprite
    if (color.a == 0.0) discard;

    out_color = DEPTH_VIEW
        ? vec4(depth_view_color(gl_FragCoord.z * DEPTH_FAR), 1.0)
        : vec4(color.rgb, 1.0);
}
