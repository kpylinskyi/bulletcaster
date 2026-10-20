#include "render/gpu/pipeline/sprite_stage.h"

#include <SDL3/SDL.h>

#include "render/gpu/scene_internal.h"
#include "render/gpu/pipeline/pipeline_internal.h"
#include "render/gpu/texture.h"
#include "render/gpu/texture_internal.h"
#include "world/sprite.h"
#include "world/world.h"

typedef struct {
    float world[4];
    float texture[4];
} SpriteInstance;

static SDL_GPUGraphicsPipeline *pipeline = NULL;
static SDL_GPUBuffer *instance_buffer = NULL;
static SDL_GPUTransferBuffer *instance_transfer = NULL;
static int instance_capacity = 0;

bool sprite_stage_init(SDL_GPUDevice *device) {
    if (!device) return false;

    pipeline = pipeline_internal_create(device,
        "sprite.vert", (ShaderResources) { .storage_buffers = 1, .uniform_buffers = 1 },
        "sprite.frag", (ShaderResources) { .samplers = 1 },
        SDL_GPU_COMPAREOP_LESS);
    if (!pipeline) {
        sprite_stage_teardown(device);
        return false;
    }

    instance_capacity = world_get_sprites_count();
    if (instance_capacity > 0) {
        const Uint32 size = (Uint32) instance_capacity * (Uint32) sizeof(SpriteInstance);
        instance_buffer = SDL_CreateGPUBuffer(device, &(SDL_GPUBufferCreateInfo) {
            .usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ,
            .size = size
        });
        instance_transfer = SDL_CreateGPUTransferBuffer(device, &(SDL_GPUTransferBufferCreateInfo) {
            .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
            .size = size
        });
        if (!instance_buffer || !instance_transfer) {
            SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create sprite instance buffers: %s", SDL_GetError());
            sprite_stage_teardown(device);
            return false;
        }
    }

    return true;
}

void sprite_stage_teardown(SDL_GPUDevice *device) {
    if (device) {
        if (pipeline) SDL_ReleaseGPUGraphicsPipeline(device, pipeline);
        if (instance_buffer) SDL_ReleaseGPUBuffer(device, instance_buffer);
        if (instance_transfer) SDL_ReleaseGPUTransferBuffer(device, instance_transfer);
    }
    pipeline = NULL;
    instance_buffer = NULL;
    instance_transfer = NULL;
    instance_capacity = 0;
}

bool sprite_stage_upload(SDL_GPUDevice *device, SDL_GPUCommandBuffer *cmd, Uint32 *instance_count) {
    if (!device || !cmd || !instance_count) return false;
    *instance_count = 0;
    if (instance_capacity <= 0) return true;

    SpriteInstance *instances = SDL_MapGPUTransferBuffer(device, instance_transfer, true);
    if (!instances) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to map sprite transfer buffer: %s", SDL_GetError());
        return false;
    }

    Uint32 count = 0;
    for (int i = 0; i < instance_capacity; ++i) {
        const Sprite sprite = world_get_sprite(i);
        const int texture_width = texture_get_sprite_width(sprite.texture);
        const int texture_height = texture_get_sprite_height(sprite.texture);
        if (texture_width <= 0 || texture_height <= 0) continue;

        instances[count++] = (SpriteInstance) {
            .world = {
                (float) sprite.x,
                (float) sprite.y,
                (float) texture_width / TILE_TEXTURE_WIDTH,
                (float) texture_height / TILE_TEXTURE_HEIGHT
            },
            .texture = {
                (float) texture_width,
                (float) texture_height,
                (float) sprite.texture,
                0.0f
            }
        };
    }

    SDL_UnmapGPUTransferBuffer(device, instance_transfer);
    if (count == 0) return true;

    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(cmd);
    if (!copy) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to begin sprite upload pass: %s", SDL_GetError());
        return false;
    }
    SDL_UploadToGPUBuffer(copy,
        &(SDL_GPUTransferBufferLocation) { .transfer_buffer = instance_transfer },
        &(SDL_GPUBufferRegion) {
            .buffer = instance_buffer,
            .size = count * (Uint32) sizeof(SpriteInstance)
        },
        true);
    SDL_EndGPUCopyPass(copy);
    *instance_count = count;
    return true;
}

void sprite_stage_record(SDL_GPURenderPass *pass, const Uint32 instance_count) {
    if (instance_count == 0) return;

    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    SDL_BindGPUVertexStorageBuffers(pass, 0, &instance_buffer, 1);
    SDL_GPUSampler *sampler = scene_internal_get_sampler();
    SDL_BindGPUFragmentSamplers(pass, 0, &(SDL_GPUTextureSamplerBinding) {
        .texture = texture_internal_get_sprites(),
        .sampler = sampler
    }, 1);
    SDL_DrawGPUPrimitives(pass, 6, instance_count, 0, 0);
}