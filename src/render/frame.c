#include "render/frame.h"

#include <SDL3/SDL.h>

#include <math.h>

#include "render/renderer_2d.h"
#include "render/video.h"
#include "render/video_internal.h"


void frame_present(const FrameView *view) {
    if (!view) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot present a frame without its view");
        return;
    }

    SDL_Renderer *renderer = video_internal_get_renderer();
    SDL_Texture *scene_texture = video_internal_get_scene_texture();
    if (!renderer || !scene_texture) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot present frame before video and 3D renderer initialization");
        return;
    }

    const double center_x = (double) video_get_width() / 2.0;
    const double center_y = (double) video_get_height() / 2.0;

    SDL_SetRenderDrawColor(renderer, 111, 111, 111, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderFillRect(renderer, NULL);

    renderer_2d_draw(renderer);
    SDL_RenderPresent(renderer);
}
