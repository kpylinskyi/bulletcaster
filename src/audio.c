//
// Created by Kyrylo Pylinskyi on 29/09/2026.
//

#include "audio.h"

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

static bool mixer_ready = false;
static MIX_Mixer *mixer;
static MIX_Audio *sounds[SOUND_COUNT];

static const char *sound_paths[SOUND_COUNT] = {
    [SOUND_FOOTSTEP] = "assets/sounds/footstep.wav",
};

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

    for (int i = 0; i < SOUND_COUNT; ++i) {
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
    if (!mixer || (int) id > 0 || (int) id >= SOUND_COUNT || !sounds[id]) return;

    if (!MIX_PlayAudio(mixer, sounds[id])) {
        SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO, "Failed to play sound %d: %s", (int)id, SDL_GetError());
    }
}

void audio_set_volume(const float gain) {
    MIX_SetMixerGain(mixer, gain);
}