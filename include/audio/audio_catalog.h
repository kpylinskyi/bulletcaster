//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#ifndef BULLETCASTER_AUDIO_CATALOG_H
#define BULLETCASTER_AUDIO_CATALOG_H

// Sound IDs and their asset filenames (without file extensions).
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
    SOUND_NONE = 0,
    SOUND_LIST(SOUND_ENUM_ENTRY)
    SOUND_COUNT
} SoundId;

#undef SOUND_ENUM_ENTRY

const char *audio_catalog_path(SoundId id);

#endif //BULLETCASTER_AUDIO_CATALOG_H
