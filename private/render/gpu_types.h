//
// Created by Kyrylo Pylinskyi on 21/10/2026.
//

#ifndef BULLETCASTER_GPU_TYPES_H
#define BULLETCASTER_GPU_TYPES_H

#include <SDL3/SDL_stdinc.h>

typedef struct CameraUniforms {
    float pos_dir[4];
    float plane_screen[4];
    float projection[4];
    Sint32 surfaces[4];
    Sint32 debug[4];
} CameraUniforms;

_Static_assert(sizeof(CameraUniforms) == 80, "CameraUniforms must match camera.glsl std140 layout");

typedef struct SpriteInstance {
    float world[4];
    float texture[4];
} SpriteInstance;

_Static_assert(sizeof(SpriteInstance) == 32, "SpriteInstance must match sprite.vert std430 layout");

#endif //BULLETCASTER_GPU_TYPES_H
