//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#ifndef BULLETCASTER_AUDIO_EFFECTS_FOOTSTEP_H
#define BULLETCASTER_AUDIO_EFFECTS_FOOTSTEP_H

typedef enum {
    FOOTSTEP_CONCRETE,
    FOOTSTEP_METAL,
    FOOTSTEP_SAND,
    FOOTSTEP_WATER,
    FOOTSTEP_WOOD,
    FOOTSTEP_SURFACE_COUNT
} FootstepSurface;

void audio_play_footstep(FootstepSurface surface);

#endif //BULLETCASTER_AUDIO_EFFECTS_FOOTSTEP_H
