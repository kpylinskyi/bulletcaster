//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#include "audio/audio_effects_footstep.h"

#include "audio/audio.h"
#include "core/mathutil.h"
#include "core/rand.h"

static const SoundId concrete_steps[] = {
    SOUND_FOOTSTEP_CONCRETE_1,
    SOUND_FOOTSTEP_CONCRETE_2,
    SOUND_FOOTSTEP_CONCRETE_3,
    SOUND_FOOTSTEP_CONCRETE_4,
};
static const SoundId metal_steps[] = {
    SOUND_FOOTSTEP_METAL_2,
    SOUND_FOOTSTEP_METAL_3,
    SOUND_FOOTSTEP_METAL_4,
};
static const SoundId sand_steps[] = {
    SOUND_FOOTSTEP_SAND_1,
    SOUND_FOOTSTEP_SAND_2,
    SOUND_FOOTSTEP_SAND_3,
    SOUND_FOOTSTEP_SAND_4,
};
static const SoundId water_steps[] = {
    SOUND_FOOTSTEP_WATER_1,
    SOUND_FOOTSTEP_WATER_2,
    SOUND_FOOTSTEP_WATER_3,
};
static const SoundId wood_steps[] = {
    SOUND_FOOTSTEP_WOOD_1,
    SOUND_FOOTSTEP_WOOD_2,
    SOUND_FOOTSTEP_WOOD_3,
    SOUND_FOOTSTEP_WOOD_4,
};

typedef struct {
    const SoundId *sounds;
    int count;
    int last;
} FootstepGroup;

static FootstepGroup footsteps[FOOTSTEP_SURFACE_COUNT] = {
    [FOOTSTEP_CONCRETE] = { .sounds = concrete_steps, .count = COUNT_OF(concrete_steps), .last = -1 },
    [FOOTSTEP_METAL] = { .sounds = metal_steps, .count = COUNT_OF(metal_steps), .last = -1 },
    [FOOTSTEP_SAND] = { .sounds = sand_steps, .count = COUNT_OF(sand_steps), .last = -1 },
    [FOOTSTEP_WATER] = { .sounds = water_steps, .count = COUNT_OF(water_steps), .last = -1 },
    [FOOTSTEP_WOOD] = { .sounds = wood_steps, .count = COUNT_OF(wood_steps), .last = -1 },
};

void audio_play_footstep(const FootstepSurface surface) {
    if ((int) surface < 0 || (int) surface >= FOOTSTEP_SURFACE_COUNT) {
        return;
    }

    FootstepGroup *group = &footsteps[surface];

    int pick = 0;
    if (group->count > 1) {
        const bool avoid_last = group->last >= 0;
        pick = RAND_RANGE(0, group->count - (avoid_last ? 1 : 0) - 1);
        if (avoid_last && pick >= group->last) {
            ++pick;
        }
    }

    group->last = pick;

    audio_set_volume(RAND_RANGE(0.1f, 0.5f));
    audio_set_pitch(RAND_RANGE(0.85f, 1.15f));
    audio_play(group->sounds[pick]);
}
