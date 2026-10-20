#ifndef BULLETCASTER_VIDEO_INTERNAL_H
#define BULLETCASTER_VIDEO_INTERNAL_H

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_render.h>

SDL_GPUDevice *video_internal_get_device(void);
SDL_Renderer *video_internal_get_renderer(void);
SDL_Texture *video_internal_get_scene_texture(void);

#endif //BULLETCASTER_VIDEO_INTERNAL_H
