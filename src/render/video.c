//
// Created by Kyrylo Pylinskyi on 25/08/2026.
//

#include "render/video.h"
#include "render/video_internal.h"
#include "render/shader.h"

#include <SDL3/SDL.h>

#include <math.h>

enum {
    VIDEO_WIDTH = 1920,
    VIDEO_HEIGHT = 1280
};

enum {
    DEBUG_TEXT_MAX_LINES = 16,
    DEBUG_TEXT_MAX_CHARS = 64
};

#ifdef NDEBUG
static const bool gpu_debug_mode = false;
#else
static const bool gpu_debug_mode = true;
#endif

static SDL_Window *window = NULL;
static SDL_GPUDevice *device = NULL;
static SDL_Renderer *renderer = NULL;

// NULL when the CPU renderer is used instead
static SDL_GPUTexture *scene_color = NULL;
static SDL_GPUTexture *scene_depth = NULL;
static SDL_GPUTextureFormat scene_depth_format = SDL_GPU_TEXTUREFORMAT_INVALID;
// renderer-side view of scene_color (GPU) or streamed scene_pixels (CPU),
// used to composite the scene onto the window
static SDL_Texture *scene_texture = NULL;
// CPU renderer framebuffer, SDL_PIXELFORMAT_RGBA32
static Uint32 *scene_pixels = NULL;

static double view_roll = 0.0;
static double view_shear = 0.0;

static const float debug_text_scale = 3.0f;
static const float debug_text_padding = 4.0f;

static char debug_text_lines[DEBUG_TEXT_MAX_LINES][DEBUG_TEXT_MAX_CHARS];
static int debug_text_line_count = 0;

static bool create_cpu_scene_target(void) {
    scene_pixels = SDL_malloc((size_t) VIDEO_WIDTH * (size_t) VIDEO_HEIGHT * sizeof(*scene_pixels));
    if (!scene_pixels) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to allocate CPU framebuffer");
        return false;
    }

    scene_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING,
        VIDEO_WIDTH, VIDEO_HEIGHT);
    if (!scene_texture) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create scene texture: %s", SDL_GetError());
        return false;
    }

    SDL_SetTextureBlendMode(scene_texture, SDL_BLENDMODE_NONE);

    return true;
}

static bool create_gpu_scene_targets(void) {
    scene_color = SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo) {
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = VIDEO_SCENE_COLOR_FORMAT,
        .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = VIDEO_WIDTH,
        .height = VIDEO_HEIGHT,
        .layer_count_or_depth = 1,
        .num_levels = 1
    });
    if (!scene_color) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create scene color target: %s", SDL_GetError());
        return false;
    }

    scene_depth_format = SDL_GPUTextureSupportsFormat(
        device,
        SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        SDL_GPU_TEXTURETYPE_2D,
        SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET
    ) ? SDL_GPU_TEXTUREFORMAT_D32_FLOAT : SDL_GPU_TEXTUREFORMAT_D16_UNORM;

    scene_depth = SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo) {
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = scene_depth_format,
        .usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
        .width = VIDEO_WIDTH,
        .height = VIDEO_HEIGHT,
        .layer_count_or_depth = 1,
        .num_levels = 1
    });
    if (!scene_depth) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create scene depth target: %s", SDL_GetError());
        return false;
    }

    const SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER, scene_color);
    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_RGBA32);
    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, VIDEO_WIDTH);
    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, VIDEO_HEIGHT);
    scene_texture = SDL_CreateTextureWithProperties(renderer, props);
    SDL_DestroyProperties(props);

    if (!scene_texture) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to wrap scene target: %s", SDL_GetError());
        return false;
    }

    SDL_SetTextureBlendMode(scene_texture, SDL_BLENDMODE_NONE);

    return true;
}

static bool init_gpu_renderer(void) {
    const SDL_PropertiesID device_props = SDL_GetGPUDeviceProperties(device);
    const char *gpu_name = SDL_GetStringProperty(device_props, SDL_PROP_GPU_DEVICE_NAME_STRING, "unknown");
    const char *gpu_driver = SDL_GetGPUDeviceDriver(device);
    const char *driver_info = SDL_GetStringProperty(device_props,SDL_PROP_GPU_DEVICE_DRIVER_INFO_STRING,NULL);

    if (driver_info && driver_info[0] != '\0') {
        SDL_Log("GPU: %s (%s, %s)", gpu_name, gpu_driver, driver_info);
    } else {
        SDL_Log("GPU: %s (%s)", gpu_name, gpu_driver);
    }

    // the 2D renderer shares our device, so it can composite the scene texture
    renderer = SDL_CreateGPURenderer(device, window);
    if (!renderer) {
        SDL_LogError(
            SDL_LOG_CATEGORY_RENDER,
            "Failed to create renderer: %s",
            SDL_GetError()
        );

        return false;
    }

    return true;
}

bool video_init(const bool force_cpu) {
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        SDL_LogError(
            SDL_LOG_CATEGORY_VIDEO,
            "Failed to initialize video subsystem: %s",
            SDL_GetError()
        );

        return false;
    }

    window = SDL_CreateWindow(
        "Bullet Caster",
        VIDEO_WIDTH,
        VIDEO_HEIGHT,
        SDL_WINDOW_RESIZABLE
    );
    if (!window) {
        SDL_LogError(
            SDL_LOG_CATEGORY_VIDEO,
            "Failed to create window: %s",
            SDL_GetError()
        );

        goto fail;
    }

    if (force_cpu) {
        SDL_Log("CPU renderer forced with --force-cpu");
    } else {
        device = SDL_CreateGPUDevice(SHADER_FORMAT, gpu_debug_mode, NULL);
        if (!device) {
            SDL_LogWarn(
                SDL_LOG_CATEGORY_RENDER,
                "Failed to create GPU device, falling back to the CPU renderer: %s",
                SDL_GetError()
            );
        }
    }

    if (!device) {
        renderer = SDL_CreateRenderer(window, NULL);
        if (!renderer) {
            SDL_LogError(
                SDL_LOG_CATEGORY_RENDER,
                "Failed to create renderer: %s",
                SDL_GetError()
            );

            goto fail;
        }

        SDL_Log("Renderer: CPU (presented with %s)", SDL_GetRendererName(renderer));
    } else if (!init_gpu_renderer()) {
        goto fail;
    }

    SDL_SetRenderVSync(renderer, SDL_RENDERER_VSYNC_DISABLED);

    SDL_SetRenderLogicalPresentation(
        renderer,
        VIDEO_WIDTH,
        VIDEO_HEIGHT,
        SDL_LOGICAL_PRESENTATION_LETTERBOX
    );

    if (!(device ? create_gpu_scene_targets() : create_cpu_scene_target())) {
        goto fail;
    }

    return true;

fail:
    video_teardown();

    return false;
}


void video_set_mouse_relative_mode(const bool enabled) {
    if (window) {
        SDL_SetWindowRelativeMouseMode(window, enabled);
    }
}

void video_set_view_transform(const double roll_angle, const double shear_amount) {
    view_roll = isfinite(roll_angle) ? roll_angle : 0.0;
    view_shear = isfinite(shear_amount) ? shear_amount : 0.0;
}

void video_debug_text(const char *fmt, ...) {
    if (debug_text_line_count >= DEBUG_TEXT_MAX_LINES) return;

    va_list args;
    va_start(args, fmt);
    SDL_vsnprintf(debug_text_lines[debug_text_line_count], DEBUG_TEXT_MAX_CHARS, fmt, args);
    va_end(args);

    debug_text_line_count++;
}

static void video_render_debug_text(void) {
    if (debug_text_line_count == 0) return;

    const float line_height = (float) SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + 2.0f;

    size_t longest = 0;
    for (int i = 0; i < debug_text_line_count; ++i) {
        const size_t len = SDL_strlen(debug_text_lines[i]);
        if (len > longest) longest = len;
    }

    SDL_SetRenderScale(renderer, debug_text_scale, debug_text_scale);

    const SDL_FRect background = {
        0.0f,
        0.0f,
        (float) longest * (float) SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + debug_text_padding * 2.0f,
        (float) debug_text_line_count * line_height + debug_text_padding * 2.0f
    };
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 160);
    SDL_RenderFillRect(renderer, &background);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    for (int i = 0; i < debug_text_line_count; ++i) {
        SDL_RenderDebugText(
            renderer,
            debug_text_padding,
            debug_text_padding + (float) i * line_height,
            debug_text_lines[i]
        );
    }

    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    debug_text_line_count = 0;
}

// where a scene pixel lands on screen: un-roll around the center, then shear rows sideways
static SDL_FPoint view_transform_point(const double x, const double y) {
    const double center_x = (double) VIDEO_WIDTH / 2.0;
    const double center_y = (double) VIDEO_HEIGHT / 2.0;
    const double cosine = cos(view_roll);
    const double sine = sin(view_roll);

    const double offset_x = x - center_x;
    const double offset_y = y - center_y;
    const double rolled_x = center_x + cosine * offset_x - sine * offset_y;
    const double rolled_y = center_y + sine * offset_x + cosine * offset_y;

    return (SDL_FPoint) {
        (float) (rolled_x + view_shear * (rolled_y - center_y)),
        (float) rolled_y
    };
}

void video_present(void) {
    if (!renderer || !scene_texture) return;

    if (scene_pixels) {
        SDL_UpdateTexture(scene_texture, NULL, scene_pixels, VIDEO_WIDTH * (int) sizeof(*scene_pixels));
    }

    // letterbox bars
    SDL_SetRenderDrawColor(renderer, 111, 111, 111, 255);
    SDL_RenderClear(renderer);

    // black where roll/shear pulls the scene away from the edges
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderFillRect(renderer, NULL);

    // roll and shear are both affine, so the whole effect is one textured parallelogram
    const SDL_FPoint origin = view_transform_point(0.0, 0.0);
    const SDL_FPoint right = view_transform_point(VIDEO_WIDTH, 0.0);
    const SDL_FPoint down = view_transform_point(0.0, VIDEO_HEIGHT);
    SDL_RenderTextureAffine(renderer, scene_texture, NULL, &origin, &right, &down);

    video_render_debug_text();

    SDL_RenderPresent(renderer);
}

void video_teardown(void) {
    video_set_mouse_relative_mode(false);

    if (device)
        SDL_WaitForGPUIdle(device);

    if (scene_texture)
        SDL_DestroyTexture(scene_texture);

    if (renderer)
        SDL_DestroyRenderer(renderer);

    if (scene_color)
        SDL_ReleaseGPUTexture(device, scene_color);

    if (scene_depth)
        SDL_ReleaseGPUTexture(device, scene_depth);

    if (device)
        SDL_DestroyGPUDevice(device);

    SDL_free(scene_pixels);

    if (window)
        SDL_DestroyWindow(window);

    SDL_QuitSubSystem(SDL_INIT_VIDEO);

    scene_texture = NULL;
    scene_pixels = NULL;
    scene_color = NULL;
    scene_depth = NULL;
    renderer = NULL;
    device = NULL;
    window = NULL;
}

SDL_GPUDevice *video_internal_get_device(void) {
    return device;
}

Uint32 *video_internal_get_scene_pixels(void) {
    return scene_pixels;
}

SDL_GPUTexture *video_internal_get_scene_color(void) {
    return scene_color;
}

SDL_GPUTexture *video_internal_get_scene_depth(void) {
    return scene_depth;
}

SDL_GPUTextureFormat video_internal_get_scene_depth_format(void) {
    return scene_depth_format;
}

int video_get_width(void) {
    return VIDEO_WIDTH;
}

int video_get_height(void) {
    return VIDEO_HEIGHT;
}
