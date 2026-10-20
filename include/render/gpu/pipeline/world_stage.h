//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_WORLD_STAGE_H
#define BULLETCASTER_WORLD_STAGE_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

bool world_stage_init(SDL_GPUDevice *device);
void world_stage_teardown(SDL_GPUDevice *device);
void world_stage_record(SDL_GPURenderPass *pass);

#endif //BULLETCASTER_WORLD_STAGE_H
