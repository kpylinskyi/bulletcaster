//
// Created by Kyrylo Pylinskyi on 10/10/2026.
//

#ifndef BULLETCASTER_VIDEO_EFFECTS_H
#define BULLETCASTER_VIDEO_EFFECTS_H

#include <stdbool.h>

bool video_effects_init(void);
void video_effects_teardown(void);

void video_effects_apply_shear(double shear_amount);
void video_effects_apply_roll(double roll_angle);

#endif //BULLETCASTER_VIDEO_EFFECTS_H
