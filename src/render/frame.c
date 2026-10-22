//
// Created by Kyrylo Pylinskyi on 20/10/2026.
//

#include "render/frame.h"

#include <SDL3/SDL.h>

#include <math.h>

#include "render/renderer_2d.h"
#include "render/video.h"
#include "render/video_internal.h"

// where a scene pixel lands on screen: un-roll around the center, then shear rows sideways
static SDL_FPoint view_transform_point(const FrameView *view, const double x, const double y) {
    const double center_x = (double) video_get_width() / 2.0;
    const double center_y = (double) video_get_height() / 2.0;
    const double roll = isfinite(view->roll) ? view->roll : 0.0;
    const double shear = isfinite(view->shear) ? view->shear : 0.0;
    const double cosine = cos(roll);
    const double sine = sin(roll);

    const double offset_x = x - center_x;
    const double offset_y = y - center_y;
    const double rolled_x = center_x + cosine * offset_x - sine * offset_y;
    const double rolled_y = center_y + sine * offset_x + cosine * offset_y;

    return (SDL_FPoint) {
        (float) (rolled_x + shear * (rolled_y - center_y)),
        (float) rolled_y
    };
}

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

    SDL_SetRenderDrawColor(renderer, 111, 111, 111, 255);
    SDL_RenderClear(renderer);

    // black where roll/shear pulls the scene away from the edges
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderFillRect(renderer, NULL);

    // roll and shear are both affine, so the whole effect is one textured parallelogram
    const SDL_FPoint origin = view_transform_point(view, 0.0, 0.0);
    const SDL_FPoint right = view_transform_point(view, video_get_width(), 0.0);
    const SDL_FPoint down = view_transform_point(view, 0.0, video_get_height());
    SDL_RenderTextureAffine(renderer, scene_texture, NULL, &origin, &right, &down);

    renderer_2d_draw(renderer);
    SDL_RenderPresent(renderer);
}
