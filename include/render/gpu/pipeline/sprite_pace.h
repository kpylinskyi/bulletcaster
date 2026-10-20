//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_SPRITE_STAGE_H
#define BULLETCASTER_SPRITE_STAGE_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

bool sprite_pace_init(SDL_GPUDevice *device);
void sprite_pace_teardown(SDL_GPUDevice *device);
bool sprite_pace_upload(SDL_GPUDevice *device, SDL_GPUCommandBuffer *cmd, Uint32 *instance_count);
void sprite_pace_record(SDL_GPURenderPass *pass, Uint32 instance_count);

#endif //BULLETCASTER_SPRITE_STAGE_H
