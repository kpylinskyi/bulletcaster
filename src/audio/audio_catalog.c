//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#include "audio/audio_catalog.h"

#include <stddef.h>

#define SOUND_PATH_ENTRY(name, file) [name] = "assets/sounds/" file ".wav",

static const char *const sound_paths[SOUND_COUNT] = {
    SOUND_LIST(SOUND_PATH_ENTRY)
};

#undef SOUND_PATH_ENTRY

const char *audio_catalog_path(const SoundId id) {
    if ((int) id <= SOUND_NONE || (int) id >= SOUND_COUNT) {
        return NULL;
    }

    return sound_paths[id];
}
