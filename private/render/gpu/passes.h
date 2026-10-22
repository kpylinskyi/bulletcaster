//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_PASSES_H
#define BULLETCASTER_PASSES_H

#include <stdbool.h>

#include "render/gpu/gpu_device.h"

// scene_width: one wall ray is cast per column of the scene
bool passes_init(GpuDevice * gpu, int scene_width);
void passes_teardown(void);

#endif //BULLETCASTER_PASSES_H
