//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include "render/gpu/passes.h"

#include <SDL3/SDL.h>

#include "render/gpu/gpu_resources.h"
#include "render/gpu/passes/sprite_pass.h"
#include "render/gpu/scene.h"
#include "render/gpu/passes/world_pass.h"

static GpuDevice * gpu = NULL;

bool passes_init(GpuDevice * gpu_device, const int scene_width) {
    if (!gpu_device) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot initialize pipeline without a GPU device");
        return false;
    }

    if (gpu) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Render passes are already initialized");
        return false;
    }

    gpu = gpu_device;
    if (!world_pass_init(gpu, scene_width) || !sprite_pass_init(gpu)) {
        passes_teardown();
        return false;
    }

    return true;
}

void passes_teardown(void) {
    if (!gpu) return;

    sprite_pass_teardown(gpu);
    world_pass_teardown(gpu);
    gpu = NULL;
}

SDL_GPUGraphicsPipeline *passes_create_graphics_pipeline(
    const GpuDevice * gpu_device,
    const char *vertex_name, const ShaderResources vertex_resources,
    const char *fragment_name, const ShaderResources fragment_resources,
    const SDL_GPUTextureFormat color_format,
    const SDL_GPUCompareOp depth_compare,
    const SDL_GPUTextureFormat depth_format
) {
    SDL_GPUDevice *device = gpu_device_handle(gpu_device);
    if (!device) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot create a graphics pipeline without a GPU device");
        return NULL;
    }

    SDL_GPUShader *vertex = shader_load(gpu_device, vertex_name, vertex_resources);
    SDL_GPUShader *fragment = shader_load(gpu_device, fragment_name, fragment_resources);
    SDL_GPUGraphicsPipeline *pipeline = NULL;
    const bool has_depth = depth_format != SDL_GPU_TEXTUREFORMAT_INVALID;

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
                .enable_depth_test = has_depth,
                .enable_depth_write = has_depth
            },
            .target_info = {
                .color_target_descriptions = &(SDL_GPUColorTargetDescription) {
                    .format = color_format
                },
                .num_color_targets = 1,
                .depth_stencil_format = depth_format,
                .has_depth_stencil_target = has_depth
            }
        });
        if (!pipeline) {
            SDL_LogError(SDL_LOG_CATEGORY_RENDER,
                "Failed to create graphics pipeline '%s' + '%s': %s",
                vertex_name, fragment_name, SDL_GetError());
        }
    }

    gpu_shader_release(gpu_device, &vertex);
    gpu_shader_release(gpu_device, &fragment);
    return pipeline;
}
