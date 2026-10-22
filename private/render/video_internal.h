#ifndef BULLETCASTER_VIDEO_INTERNAL_H
#define BULLETCASTER_VIDEO_INTERNAL_H

#include <SDL3/SDL_gpu.h>

#define VIDEO_SCENE_COLOR_FORMAT SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM

// NULL when the CPU renderer is used
SDL_GPUDevice *video_internal_get_device(void);

// CPU renderer framebuffer, video_get_width() x video_get_height() in SDL_PIXELFORMAT_RGBA32,
// NULL when the GPU renders the scene
Uint32 *video_internal_get_scene_pixels(void);

// offscreen targets the 3D scene is rendered into before presentation
SDL_GPUTexture *video_internal_get_scene_color(void);
SDL_GPUTexture *video_internal_get_scene_depth(void);
SDL_GPUTextureFormat video_internal_get_scene_depth_format(void);

#endif //BULLETCASTER_VIDEO_INTERNAL_H
