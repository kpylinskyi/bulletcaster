//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include <math.h>

#include <SDL3/SDL.h>

#include "render/renderer.h"

#include "render/gpu/texture.h"
#include "render/gpu/scene.h"
#include "render/gpu/scene_internal.h"
#include "render/video.h"
#include "render/video_internal.h"
#include "player/player.h"
#include "render/gpu/shader_internal.h"
#include "render/gpu/texture_internal.h"
#include "world/world.h"

// walls, floor and ceiling are ray cast per pixel in shaders/world.frag,
// sprites are projected billboards in shaders/sprite.vert;
// this file only feeds them the camera and the world

// depth is linear distance / far plane, anything further is clamped to the far plane
static const float raycast_depth_far = 256.0f;

static const TileTextureId raycast_ceiling_tile = TILE_BLUE_BRICK_LIGHT;
static const TileTextureId raycast_floor_tile = TILE_ROCK_DARK;

_Static_assert(TILE_COUNT <= 256, "Map is uploaded as an 8-bit texture");

// Must match shaders/camera.glsl (std140).
typedef struct {
    float pos_dir[4];
    float plane_screen[4];
    float projection[4];
    Sint32 surfaces[4];
} CameraUniforms;

// Must match SpriteInstance in shaders/sprite.vert (std430).
typedef struct {
    float world[4];
    float texture[4];
} SpriteInstance;

static SDL_GPUGraphicsPipeline *world_pipeline = NULL;
static SDL_GPUGraphicsPipeline *sprite_pipeline = NULL;
static SDL_GPUSampler *nearest_sampler = NULL;
static SDL_GPUTexture *map_texture = NULL;

static SDL_GPUBuffer *sprite_buffer = NULL;
static SDL_GPUTransferBuffer *sprite_transfer = NULL;
static int sprite_capacity = 0;

static SDL_GPUGraphicsPipeline *create_pipeline(
    SDL_GPUDevice *device,
    const char *vertex_name, const ShaderResources vertex_resources,
    const char *fragment_name, const ShaderResources fragment_resources,
    const SDL_GPUCompareOp depth_compare
) {
    SDL_GPUShader *vertex = shader_internal_load(device, vertex_name, vertex_resources);
    SDL_GPUShader *fragment = shader_internal_load(device, fragment_name, fragment_resources);

    SDL_GPUGraphicsPipeline *pipeline = NULL;

    if (vertex && fragment) {
        pipeline = SDL_CreateGPUGraphicsPipeline(device, &(SDL_GPUGraphicsPipelineCreateInfo) {
            .vertex_shader = vertex,
            .fragment_shader = fragment,
            .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
            .rasterizer_state = {
                .fill_mode = SDL_GPU_FILLMODE_FILL,
                .cull_mode = SDL_GPU_CULLMODE_NONE
            },
            .depth_stencil_state = {
                .compare_op = depth_compare,
                .enable_depth_test = true,
                .enable_depth_write = true
            },
            .target_info = {
                .color_target_descriptions = &(SDL_GPUColorTargetDescription) {
                    .format = SCENE_COLOR_FORMAT
                },
                .num_color_targets = 1,
                .depth_stencil_format = scene_internal_get_depth_format(),
                .has_depth_stencil_target = true
            }
        });

        if (!pipeline) {
            SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create pipeline '%s' + '%s': %s",
                vertex_name, fragment_name, SDL_GetError());
        }
    }

    if (vertex) SDL_ReleaseGPUShader(device, vertex);
    if (fragment) SDL_ReleaseGPUShader(device, fragment);

    return pipeline;
}

static bool upload_map(SDL_GPUDevice *device) {
    map_texture = SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo) {
        .type = SDL_GPU_TEXTURETYPE_2D,
        // integer formats can't be sampled, so cells are stored normalized and
        // turned back into integers in the shader (shaders/world.frag, map_at)
        .format = SDL_GPU_TEXTUREFORMAT_R8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = MAP_W,
        .height = MAP_H,
        .layer_count_or_depth = 1,
        .num_levels = 1
    });
    if (!map_texture) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create map texture: %s", SDL_GetError());
        return false;
    }

    SDL_GPUTransferBuffer *transfer = SDL_CreateGPUTransferBuffer(device, &(SDL_GPUTransferBufferCreateInfo) {
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = MAP_W * MAP_H
    });
    if (!transfer) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create map transfer buffer: %s", SDL_GetError());
        return false;
    }

    Uint8 *cells = SDL_MapGPUTransferBuffer(device, transfer, false);
    if (!cells) {
        SDL_ReleaseGPUTransferBuffer(device, transfer);
        return false;
    }

    for (int y = 0; y < MAP_H; ++y) {
        for (int x = 0; x < MAP_W; ++x) {
            cells[y * MAP_W + x] = (Uint8) world_get_map(x, y);
        }
    }
    SDL_UnmapGPUTransferBuffer(device, transfer);

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
    if (!cmd) {
        SDL_ReleaseGPUTransferBuffer(device, transfer);
        return false;
    }

    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(cmd);
    SDL_UploadToGPUTexture(copy,
        &(SDL_GPUTextureTransferInfo) { .transfer_buffer = transfer },
        &(SDL_GPUTextureRegion) { .texture = map_texture, .w = MAP_W, .h = MAP_H, .d = 1 },
        false);
    SDL_EndGPUCopyPass(copy);

    const bool ok = SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(device, transfer);

    return ok;
}

static bool create_sprite_buffers(SDL_GPUDevice *device) {
    sprite_capacity = world_get_sprites_count();
    if (sprite_capacity <= 0) return true;

    const Uint32 size = (Uint32) sprite_capacity * (Uint32) sizeof(SpriteInstance);

    sprite_buffer = SDL_CreateGPUBuffer(device, &(SDL_GPUBufferCreateInfo) {
        .usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ,
        .size = size
    });
    sprite_transfer = SDL_CreateGPUTransferBuffer(device, &(SDL_GPUTransferBufferCreateInfo) {
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = size
    });

    if (!sprite_buffer || !sprite_transfer) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create sprite buffers: %s", SDL_GetError());
        return false;
    }

    return true;
}

bool renderer_init(void) {
    SDL_GPUDevice *device = video_internal_get_device();
    if (!device) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot initialize raycaster without a GPU device");
        return false;
    }

    if (!scene_init(device, video_get_width(), video_get_height())) {
        renderer_teardown();
        return false;
    }

    if (!video_set_scene_texture(scene_internal_get_color_texture())) {
        renderer_teardown();
        return false;
    }

    world_pipeline = create_pipeline(device,
        "world.vert", (ShaderResources) {0},
        "world.frag", (ShaderResources) { .samplers = 2, .uniform_buffers = 1 },
        SDL_GPU_COMPAREOP_ALWAYS);

    sprite_pipeline = create_pipeline(device,
        "sprite.vert", (ShaderResources) { .storage_buffers = 1, .uniform_buffers = 1 },
        "sprite.frag", (ShaderResources) { .samplers = 1 },
        SDL_GPU_COMPAREOP_LESS);

    nearest_sampler = SDL_CreateGPUSampler(device, &(SDL_GPUSamplerCreateInfo) {
        .min_filter = SDL_GPU_FILTER_NEAREST,
        .mag_filter = SDL_GPU_FILTER_NEAREST,
        .mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST,
        .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE
    });

    if (!world_pipeline || !sprite_pipeline || !nearest_sampler || !upload_map(device) || !create_sprite_buffers(device)) {
        renderer_teardown();
        return false;
    }

    return true;
}

void renderer_teardown(void) {
    SDL_GPUDevice *device = video_internal_get_device();

    // The SDL wrapper retains a reference to the scene GPU texture.
    video_set_scene_texture(NULL);

    if (device) {
        SDL_WaitForGPUIdle(device);

        if (world_pipeline) SDL_ReleaseGPUGraphicsPipeline(device, world_pipeline);
        if (sprite_pipeline) SDL_ReleaseGPUGraphicsPipeline(device, sprite_pipeline);
        if (nearest_sampler) SDL_ReleaseGPUSampler(device, nearest_sampler);
        if (map_texture) SDL_ReleaseGPUTexture(device, map_texture);
        if (sprite_buffer) SDL_ReleaseGPUBuffer(device, sprite_buffer);
        if (sprite_transfer) SDL_ReleaseGPUTransferBuffer(device, sprite_transfer);
    }

    world_pipeline = NULL;
    sprite_pipeline = NULL;
    nearest_sampler = NULL;
    map_texture = NULL;
    sprite_buffer = NULL;
    sprite_transfer = NULL;
    sprite_capacity = 0;

    scene_teardown();
}

static CameraUniforms get_camera_uniforms(void) {
    const double plane_x = player_get_plane_x();
    const double plane_y = player_get_plane_y();
    const int screen_width = video_get_width();
    const int screen_height = video_get_height();

    const double focal_length = screen_width / (2 * hypot(plane_x, plane_y));
    const int horizon_y = screen_height / 2
                        + (int) lround(focal_length * tan(player_get_pitch_offset()))
                        + (int) lround(player_get_bob_offset());

    return (CameraUniforms) {
        .pos_dir = {
            (float) player_get_pos_x(), (float) player_get_pos_y(),
            (float) player_get_dir_x(), (float) player_get_dir_y()
        },
        .plane_screen = {
            (float) plane_x, (float) plane_y,
            (float) screen_width, (float) screen_height
        },
        .projection = {
            (float) player_get_height_offset(),
            (float) focal_length,
            (float) horizon_y,
            raycast_depth_far
        },
        .surfaces = {
            raycast_ceiling_tile,
            raycast_floor_tile,
            MAP_W,
            MAP_H
        }
    };
}

static int upload_sprites(SDL_GPUDevice *device, SDL_GPUCommandBuffer *cmd) {
    if (sprite_capacity <= 0) return 0;

    SpriteInstance *instances = SDL_MapGPUTransferBuffer(device, sprite_transfer, true);
    if (!instances) return 0;

    int count = 0;
    for (int i = 0; i < sprite_capacity; ++i) {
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

    SDL_UnmapGPUTransferBuffer(device, sprite_transfer);

    if (count == 0) return 0;

    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(cmd);
    SDL_UploadToGPUBuffer(copy,
        &(SDL_GPUTransferBufferLocation) { .transfer_buffer = sprite_transfer },
        &(SDL_GPUBufferRegion) {
            .buffer = sprite_buffer,
            .size = (Uint32) count * (Uint32) sizeof(SpriteInstance)
        },
        true);
    SDL_EndGPUCopyPass(copy);

    return count;
}

void renderer_render(void) {
    SDL_GPUDevice *device = video_internal_get_device();
    if (!device || !world_pipeline) return;

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
    if (!cmd) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to acquire command buffer: %s", SDL_GetError());
        return;
    }

    const CameraUniforms camera = get_camera_uniforms();
    SDL_PushGPUVertexUniformData(cmd, 0, &camera, sizeof(camera));
    SDL_PushGPUFragmentUniformData(cmd, 0, &camera, sizeof(camera));

    const int sprite_count = upload_sprites(device, cmd);

    SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(cmd,
        &(SDL_GPUColorTargetInfo) {
            .texture = scene_internal_get_color_texture(),
            // the world pass writes every pixel
            .load_op = SDL_GPU_LOADOP_DONT_CARE,
            .store_op = SDL_GPU_STOREOP_STORE
        },
        1,
        &(SDL_GPUDepthStencilTargetInfo) {
            .texture = scene_internal_get_depth_texture(),
            .clear_depth = 1.0f,
            .load_op = SDL_GPU_LOADOP_CLEAR,
            .store_op = SDL_GPU_STOREOP_DONT_CARE,
            .stencil_load_op = SDL_GPU_LOADOP_DONT_CARE,
            .stencil_store_op = SDL_GPU_STOREOP_DONT_CARE
        });

    // walls, floor and ceiling
    SDL_BindGPUGraphicsPipeline(pass, world_pipeline);
    SDL_BindGPUFragmentSamplers(pass, 0, (SDL_GPUTextureSamplerBinding[]) {
        { .texture = map_texture, .sampler = nearest_sampler },
        { .texture = texture_internal_get_tiles(), .sampler = nearest_sampler }
    }, 2);
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);

    // sprites, occluded by the wall distance the world pass wrote to depth
    if (sprite_count > 0) {
        SDL_BindGPUGraphicsPipeline(pass, sprite_pipeline);
        SDL_BindGPUVertexStorageBuffers(pass, 0, &sprite_buffer, 1);
        SDL_BindGPUFragmentSamplers(pass, 0, &(SDL_GPUTextureSamplerBinding) {
            .texture = texture_internal_get_sprites(),
            .sampler = nearest_sampler
        }, 1);
        SDL_DrawGPUPrimitives(pass, 6, (Uint32) sprite_count, 0, 0);
    }

    SDL_EndGPURenderPass(pass);
    SDL_SubmitGPUCommandBuffer(cmd);

    video_set_view_transform(player_get_tilt_offset(), player_get_shear_offset());
}
