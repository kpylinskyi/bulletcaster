//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#ifndef BULLETCASTER_RENDERER_H
#define BULLETCASTER_RENDERER_H

#include <stdbool.h>

// requires video_init and texture_init
bool renderer_init(void);
void renderer_teardown(void);

void renderer_render(void);
void renderer_present(void);

#endif //BULLETCASTER_RENDERER_H
