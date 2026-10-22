//
// Created by Kyrylo Pylinskyi on 24/09/2026.
//

#include "render/texture.h"
#include "render/texture_internal.h"
#include "render/video_internal.h"

#include <string.h>

#include <SDL3/SDL.h>

#include "SDL3_image/SDL_image.h"
#include "core/path.h"
#include "world/sprite.h"
#include "world/tile.h"

// magenta color represents missing texture (R, G, B, A bytes)
static const Uint8 texture_missing_color[4] = {0xFF, 0x00, 0xCD, 0xFF};

// check textures size is power of two
_Static_assert((TILE_TEXTURE_WIDTH & (TILE_TEXTURE_WIDTH - 1)) == 0, "Tile width must be power of two");
_Static_assert((TILE_TEXTURE_HEIGHT & (TILE_TEXTURE_HEIGHT - 1)) == 0, "Tile height must be power of two");

static SDL_GPUTexture *tile_array = NULL;
static SDL_GPUTexture *sprite_array = NULL;

static Uint32 *tile_pixels = NULL;
static Uint32 *sprite_pixels = NULL;

static int sprite_widths[SPRITE_COUNT] = {0};
static int sprite_heights[SPRITE_COUNT] = {0};

typedef struct {
    int layer_width;
    int layer_height;
    int layer_count;
    // first valid id, layers before it get the missing texture
    int first_id;
    const char *(*asset_path)(int id);
    bool fixed_size;
    int *widths;
    int *heights;
} TextureArrayDesc;

static const char *tile_path(const int id) {
    return tile_asset_path((TileTextureId) id);
}

static const char *sprite_path(const int id) {
    return sprite_asset_path((SpriteTextureId) id);
}

static SDL_Surface *load_surface(const char *asset_path, const TextureArrayDesc *desc) {
    if (!asset_path) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Texture asset path is missing");
        return NULL;
    }

    char path[PATH_MAX_LENGTH];
    if (!path_resolve(path, sizeof(path), asset_path)) {
        return NULL;
    }

    SDL_Surface *surface = IMG_Load(path);
    if (!surface) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to load texture '%s': %s", path, SDL_GetError());
        return NULL;
    }

    // byte order R, G, B, A to match SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM
    SDL_Surface *converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(surface);
    if (!converted) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to convert '%s': %s", path, SDL_GetError());
        return NULL;
    }

    const bool wrong_size = desc->fixed_size
        ? converted->w != desc->layer_width || converted->h != desc->layer_height
        : converted->w > desc->layer_width || converted->h > desc->layer_height;
    if (wrong_size) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "'%s' is %dx%d, expected %s%dx%d",
                path, converted->w, converted->h, desc->fixed_size ? "" : "at most ",
                desc->layer_width, desc->layer_height);
        SDL_DestroySurface(converted);
        return NULL;
    }

    return converted;
}

static void fill_missing(Uint8 *layer, const int width, const int height) {
    for (int i = 0; i < width * height; ++i) {
        memcpy(&layer[i * 4], texture_missing_color, sizeof(texture_missing_color));
    }
}

// all layers back to back, RGBA32; kept after the GPU upload for the CPU renderer
static Uint32 *load_texture_layers(const TextureArrayDesc *desc) {
    const size_t layer_texels = (size_t) desc->layer_width * (size_t) desc->layer_height;

    Uint32 *layers = SDL_malloc(layer_texels * (size_t) desc->layer_count * sizeof(*layers));
    if (!layers) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to allocate texture layers");
        return NULL;
    }

    for (int id = 0; id < desc->layer_count; ++id) {
        Uint8 *layer = (Uint8 *) (layers + (size_t) id * layer_texels);
        fill_missing(layer, desc->layer_width, desc->layer_height);

        if (id < desc->first_id) continue;

        SDL_Surface *surface = load_surface(desc->asset_path(id), desc);
        if (!surface) {
            SDL_free(layers);
            return NULL;
        }

        // rows are packed at the full layer width, smaller sprites sit in the top-left corner
        for (int row = 0; row < surface->h; ++row) {
            memcpy(layer + (size_t) row * (size_t) desc->layer_width * 4u,
                (const Uint8 *) surface->pixels + (size_t) row * (size_t) surface->pitch,
                (size_t) surface->w * 4u);
        }

        if (desc->widths) desc->widths[id] = surface->w;
        if (desc->heights) desc->heights[id] = surface->h;

        SDL_DestroySurface(surface);
    }

    return layers;
}

static SDL_GPUTexture *upload_texture_array(SDL_GPUDevice *device, const TextureArrayDesc *desc, const Uint32 *layers) {
    const Uint32 layer_size = (Uint32) desc->layer_width * (Uint32) desc->layer_height * 4u;

    SDL_GPUTexture *texture = SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo) {
        .type = SDL_GPU_TEXTURETYPE_2D_ARRAY,
        .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = (Uint32) desc->layer_width,
        .height = (Uint32) desc->layer_height,
        .layer_count_or_depth = (Uint32) desc->layer_count,
        .num_levels = 1
    });
    if (!texture) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create texture array: %s", SDL_GetError());
        return NULL;
    }

    SDL_GPUTransferBuffer *transfer = SDL_CreateGPUTransferBuffer(device, &(SDL_GPUTransferBufferCreateInfo) {
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = layer_size * (Uint32) desc->layer_count
    });
    if (!transfer) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create texture transfer buffer: %s", SDL_GetError());
        SDL_ReleaseGPUTexture(device, texture);
        return NULL;
    }

    Uint8 *staging = SDL_MapGPUTransferBuffer(device, transfer, false);
    bool ok = staging != NULL;

    if (staging) {
        memcpy(staging, layers, (size_t) layer_size * (size_t) desc->layer_count);
        SDL_UnmapGPUTransferBuffer(device, transfer);
    }

    if (ok) {
        SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
        if (!cmd) {
            SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to acquire command buffer: %s", SDL_GetError());
            SDL_ReleaseGPUTransferBuffer(device, transfer);
            SDL_ReleaseGPUTexture(device, texture);
            return NULL;
        }

        SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(cmd);

        for (int id = 0; id < desc->layer_count; ++id) {
            SDL_UploadToGPUTexture(copy,
                &(SDL_GPUTextureTransferInfo) {
                    .transfer_buffer = transfer,
                    .offset = (Uint32) id * layer_size
                },
                &(SDL_GPUTextureRegion) {
                    .texture = texture,
                    .layer = (Uint32) id,
                    .w = (Uint32) desc->layer_width,
                    .h = (Uint32) desc->layer_height,
                    .d = 1
                },
                false);
        }

        SDL_EndGPUCopyPass(copy);
        ok = SDL_SubmitGPUCommandBuffer(cmd);
    }

    SDL_ReleaseGPUTransferBuffer(device, transfer);

    if (!ok) {
        SDL_ReleaseGPUTexture(device, texture);
        return NULL;
    }

    return texture;
}

bool texture_init(void) {
    const TextureArrayDesc tile_desc = {
        .layer_width = TILE_TEXTURE_WIDTH,
        .layer_height = TILE_TEXTURE_HEIGHT,
        .layer_count = TILE_COUNT,
        .first_id = TILE_NONE + 1,
        .asset_path = tile_path,
        .fixed_size = true
    };

    const TextureArrayDesc sprite_desc = {
        .layer_width = SPRITE_TEXTURE_MAX_WIDTH,
        .layer_height = SPRITE_TEXTURE_MAX_HEIGHT,
        .layer_count = SPRITE_COUNT,
        .first_id = SPRITE_NONE + 1,
        .asset_path = sprite_path,
        .fixed_size = false,
        .widths = sprite_widths,
        .heights = sprite_heights
    };

    tile_pixels = load_texture_layers(&tile_desc);
    sprite_pixels = load_texture_layers(&sprite_desc);
    if (!tile_pixels || !sprite_pixels) {
        texture_teardown();
        return false;
    }

    // without a GPU the CPU renderer samples the pixels directly
    SDL_GPUDevice *device = video_internal_get_device();
    if (device) {
        tile_array = upload_texture_array(device, &tile_desc, tile_pixels);
        sprite_array = upload_texture_array(device, &sprite_desc, sprite_pixels);

        if (!tile_array || !sprite_array) {
            texture_teardown();
            return false;
        }
    }

    SDL_Log("Loaded %d tile textures and %d sprite textures", TILE_COUNT - 1, SPRITE_COUNT - 1);
    return true;
}

void texture_teardown(void) {
    SDL_GPUDevice *device = video_internal_get_device();

    if (device && tile_array)
        SDL_ReleaseGPUTexture(device, tile_array);

    if (device && sprite_array)
        SDL_ReleaseGPUTexture(device, sprite_array);

    SDL_free(tile_pixels);
    SDL_free(sprite_pixels);

    tile_array = NULL;
    sprite_array = NULL;
    tile_pixels = NULL;
    sprite_pixels = NULL;

    memset(sprite_widths, 0, sizeof(sprite_widths));
    memset(sprite_heights, 0, sizeof(sprite_heights));
}

SDL_GPUTexture *texture_internal_get_tiles(void) {
    return tile_array;
}

SDL_GPUTexture *texture_internal_get_sprites(void) {
    return sprite_array;
}

const Uint32 *texture_internal_get_tile_pixels(void) {
    return tile_pixels;
}

const Uint32 *texture_internal_get_sprite_pixels(void) {
    return sprite_pixels;
}

int texture_get_sprite_width(const SpriteTextureId id) {
    if ((int) id <= SPRITE_NONE || (int) id >= SPRITE_COUNT) {
        return 0;
    }

    return sprite_widths[id];
}

int texture_get_sprite_height(const SpriteTextureId id) {
    if ((int) id <= SPRITE_NONE || (int) id >= SPRITE_COUNT) {
        return 0;
    }

    return sprite_heights[id];
}
