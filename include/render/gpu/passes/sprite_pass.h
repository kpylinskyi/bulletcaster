//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#ifndef BULLETCASTER_SPRITE_PASS_H
#define BULLETCASTER_SPRITE_PASS_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

bool sprite_pass_init(SDL_GPUDevice *device, SDL_GPUTextureFormat depth_format);
void sprite_pass_teardown(SDL_GPUDevice *device);
bool sprite_pass_upload(SDL_GPUDevice *device, SDL_GPUCommandBuffer *cmd, Uint32 *instance_count);
void sprite_pass_record(SDL_GPURenderPass *pass, Uint32 instance_count);

#endif //BULLETCASTER_SPRITE_PASS_H
