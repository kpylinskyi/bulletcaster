//
// Created by Kyrylo Pylinskyi on 29/09/2026.
//

#ifndef BULLETCASTER_AUDIO_H
#define BULLETCASTER_AUDIO_H

#include <stdbool.h>

#include "audio/audio_catalog.h"

bool audio_init(void);
void audio_teardown(void);

void audio_play(SoundId id);

void audio_set_pitch(float pitch);
void audio_set_volume(float gain);

#endif //BULLETCASTER_AUDIO_H
