//
// Created by Kyrylo Pylinskyi on 29/09/2026.
//

#include "audio.h"
#include "mathutil.h"

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

#include "rand.h"

#define SOUND_PATH_ENTRY(name, file) [name] = "assets/sounds/" file ".wav",

static const char *const sound_paths[SOUND_COUNT] = {
    SOUND_LIST(SOUND_PATH_ENTRY)
};

#undef SOUND_PATH_ENTRY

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

static bool mixer_ready = false;
static MIX_Mixer *mixer;
static MIX_Audio *sounds[SOUND_COUNT];

bool audio_init(void) {
    if (!MIX_Init()) {
        SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "Failed to initialize SDL_mixer: %s", SDL_GetError());
        return false;
    }

    mixer_ready = true;

    mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if (!mixer) {
        SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "Failed to create mixer: %s", SDL_GetError());
        goto fail;
    }

    for (int i = SOUND_NONE + 1; i < SOUND_COUNT; ++i) {
        sounds[i] = MIX_LoadAudio(mixer, sound_paths[i], true);
        if (!sounds[i]) {
            SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "Failed to load '%s': %s", sound_paths[i], SDL_GetError());
            goto fail;
        }
    }

    return true;

fail:
    audio_teardown();
    return false;
}

void audio_teardown(void) {
    for (int i = 0; i < SOUND_COUNT; ++i) {
        if (sounds[i]) {
            MIX_DestroyAudio(sounds[i]);
            sounds[i] = NULL;
        }
    }

    if (mixer) {
        MIX_DestroyMixer(mixer);
        mixer = NULL;
    }

    if (mixer_ready) {
        MIX_Quit();
        mixer_ready = false;
    }
}

void audio_play(const SoundId id) {
    if (!mixer || (int) id <= SOUND_NONE || (int) id >= SOUND_COUNT || !sounds[id]) return;

    if (!MIX_PlayAudio(mixer, sounds[id])) {
        SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO, "Failed to play sound %d: %s", (int)id, SDL_GetError());
    }
}

void audio_play_footstep(const FootstepSurface surface) {
    if ( (int) surface < 0 || (int) surface >= SOUND_COUNT) return;

    FootstepGroup *group = &footsteps[surface];

    int pick = 0;
    if (group->count > 1) {
        const bool avoid_last = group->last >= 0;
        pick = RAND_RANGE(0, group->count - (avoid_last ? 1 : 0) - 1);
        if (avoid_last && pick >= group->last) ++pick;
    }

    group->last = pick;

    audio_set_volume(RAND_RANGE(0.1f, 0.5f));
    audio_set_pitch(RAND_RANGE(0.85f, 1.15f));
    audio_play( group->sounds[pick] );

    // audio_set_volume(1.0f);
    // audio_set_pitch(1.0f);
}

void audio_set_pitch(const float pitch) {
    MIX_SetMixerFrequencyRatio(mixer, pitch);
}

void audio_set_volume(const float gain) {
    MIX_SetMixerGain(mixer, gain);
}