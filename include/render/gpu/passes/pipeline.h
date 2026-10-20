#ifndef BULLETCASTER_PIPELINE_H
#define BULLETCASTER_PIPELINE_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

bool pipeline_init(SDL_GPUDevice *device, SDL_GPUTextureFormat depth_format);
void pipeline_teardown(void);

#endif //BULLETCASTER_PIPELINE_H
