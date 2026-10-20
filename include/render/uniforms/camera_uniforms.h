//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_CAMERA_UNIFORMS_H
#define BULLETCASTER_CAMERA_UNIFORMS_H

#include <SDL3/SDL_stdinc.h>

typedef struct {
    float pos_dir[4];
    float plane_screen[4];
    float projection[4];
    Sint32 surfaces[4];
} CameraUniforms;

_Static_assert(sizeof(CameraUniforms) == 64, "CameraUniforms must match camera.glsl std140 layout");

#endif //BULLETCASTER_CAMERA_UNIFORMS_H
