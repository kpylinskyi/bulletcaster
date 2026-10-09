//
// Created by Kyrylo Pylinskyi on 29/09/2026.
//

#ifndef BULLETCASTER_AUDIO_H
#define BULLETCASTER_AUDIO_H

#include <stdbool.h>

// macro to store sound name and it's corresponding sound file name (without file extension)
#define SOUND_LIST(X) \
    X(SOUND_FOOTSTEP_CONCRETE_1, "footstep-on-concrete-1") \
    X(SOUND_FOOTSTEP_CONCRETE_2, "footstep-on-concrete-2") \
    X(SOUND_FOOTSTEP_CONCRETE_3, "footstep-on-concrete-3") \
    X(SOUND_FOOTSTEP_CONCRETE_4, "footstep-on-concrete-4") \
    X(SOUND_FOOTSTEP_METAL_2,    "footstep-on-metal-2") \
    X(SOUND_FOOTSTEP_METAL_3,    "footstep-on-metal-3") \
    X(SOUND_FOOTSTEP_METAL_4,    "footstep-on-metal-4") \
    X(SOUND_FOOTSTEP_SAND_1,     "footstep-on-sand-1") \
    X(SOUND_FOOTSTEP_SAND_2,     "footstep-on-sand-2") \
    X(SOUND_FOOTSTEP_SAND_3,     "footstep-on-sand-3") \
    X(SOUND_FOOTSTEP_SAND_4,     "footstep-on-sand-4") \
    X(SOUND_FOOTSTEP_WATER_1,    "footstep-on-water-1") \
    X(SOUND_FOOTSTEP_WATER_2,    "footstep-on-water-2") \
    X(SOUND_FOOTSTEP_WATER_3,    "footstep-on-water-3") \
    X(SOUND_FOOTSTEP_WOOD_1,     "footstep-on-wood-1") \
    X(SOUND_FOOTSTEP_WOOD_2,     "footstep-on-wood-2") \
    X(SOUND_FOOTSTEP_WOOD_3,     "footstep-on-wood-3") \
    X(SOUND_FOOTSTEP_WOOD_4,     "footstep-on-wood-4")

#define SOUND_ENUM_ENTRY(name, file) name,

typedef enum {
    SOUND_NONE = 0, // no sound
    SOUND_LIST(SOUND_ENUM_ENTRY)
    SOUND_COUNT
} SoundId;

#undef SOUND_ENUM_ENTRY

typedef enum {
    FOOTSTEP_CONCRETE,
    FOOTSTEP_METAL,
    FOOTSTEP_SAND,
    FOOTSTEP_WATER,
    FOOTSTEP_WOOD,
    FOOTSTEP_SURFACE_COUNT
} FootstepSurface;

bool audio_init(void);
void audio_teardown(void);

void audio_play(SoundId id);
void audio_play_footstep(FootstepSurface surface);

void audio_set_pitch(float pitch);
void audio_set_volume(float gain);

#endif //BULLETCASTER_AUDIO_H
