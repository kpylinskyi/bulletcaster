//
// Created by Kyrylo Pylinskyi on 28/08/2026.
//

#include "render/gpu/passes/pipeline.h"
#include "render/gpu/passes/pipeline_internal.h"

#include <SDL3/SDL.h>

#include "render/gpu/passes/sprite_pass.h"
#include "render/gpu/passes/world_pass.h"
#include "render/gpu/scene.h"

static SDL_GPUDevice *pipeline_device = NULL;

bool pipeline_init(SDL_GPUDevice *device, const SDL_GPUTextureFormat depth_format) {
    if (!device) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot initialize pipeline without a GPU device");
        return false;
    }

    if (pipeline_device) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Pipeline is already initialized");
        return false;
    }

    pipeline_device = device;
    if (!world_pass_init(device, depth_format) || !sprite_pass_init(device, depth_format)) {
        pipeline_teardown();
        return false;
    }

    return true;
}

void pipeline_teardown(void) {
    if (!pipeline_device) return;

    sprite_pass_teardown(pipeline_device);
    world_pass_teardown(pipeline_device);
    pipeline_device = NULL;
}

SDL_GPUGraphicsPipeline *pipeline_internal_create(
    SDL_GPUDevice *device,
    const char *vertex_name, const ShaderResources vertex_resources,
    const char *fragment_name, const ShaderResources fragment_resources,
    const SDL_GPUCompareOp depth_compare,
    const SDL_GPUTextureFormat depth_format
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
                .depth_stencil_format = depth_format,
                .has_depth_stencil_target = true
            }
        });
        if (!pipeline) {
            SDL_LogError(SDL_LOG_CATEGORY_RENDER,
                "Failed to create pipeline '%s' + '%s': %s",
                vertex_name, fragment_name, SDL_GetError());
        }
    }

    if (vertex) SDL_ReleaseGPUShader(device, vertex);
    if (fragment) SDL_ReleaseGPUShader(device, fragment);
    return pipeline;
}
