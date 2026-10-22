//
// Created by Kyrylo Pylinskyi on 29/09/2026.
//

#include "audio/audio.h"

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

#include "audio/audio_catalog.h"
#include "core/path.h"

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
        const char *asset_path = audio_catalog_path((SoundId) i);
        if (!asset_path) {
            SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "No asset path for sound %d", i);
            goto fail;
        }

        char path[PATH_MAX_LENGTH];
        if (!path_resolve(path, sizeof(path), asset_path)) {
            goto fail;
        }

        sounds[i] = MIX_LoadAudio(mixer, path, true);
        if (!sounds[i]) {
            SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "Failed to load '%s': %s", path, SDL_GetError());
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

void audio_set_pitch(const float pitch) {
    MIX_SetMixerFrequencyRatio(mixer, pitch);
}

void audio_set_volume(const float gain) {
    MIX_SetMixerGain(mixer, gain);
}