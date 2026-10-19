#ifndef BULLETCASTER_VIDEO_INTERNAL_H
#define BULLETCASTER_VIDEO_INTERNAL_H

#include <SDL3/SDL_gpu.h>

#define VIDEO_SCENE_COLOR_FORMAT SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM

SDL_GPUDevice *video_internal_get_device(void);

// offscreen targets the 3D scene is rendered into before presentation
SDL_GPUTexture *video_internal_get_scene_color(void);
SDL_GPUTexture *video_internal_get_scene_depth(void);
SDL_GPUTextureFormat video_internal_get_scene_depth_format(void);

#endif //BULLETCASTER_VIDEO_INTERNAL_H
