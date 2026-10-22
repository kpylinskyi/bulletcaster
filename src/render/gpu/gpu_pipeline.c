//
// Created by Kyrylo Pylinskyi on 22/10/2026.
//

#include "render/gpu/gpu_pipeline.h"

#include <SDL3/SDL.h>

#include "render/gpu/gpu_resources.h"

static const char * gpu_pipeline_name(const GpuGraphicsPipelineDesc * desc) {
    return desc && desc->debug_name ? desc->debug_name : "unnamed";
}

static bool gpu_pipeline_desc_valid(const GpuGraphicsPipelineDesc * desc) {
    const char * name = gpu_pipeline_name(desc);

    if (!desc || !desc->vertex || !desc->fragment) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Pipeline '%s' needs a vertex and a fragment shader", name);
        return false;
    }

    if (desc->color_format == SDL_GPU_TEXTUREFORMAT_INVALID) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Pipeline '%s' needs a color format", name);
        return false;
    }

    const bool has_depth_target = desc->depth_format != SDL_GPU_TEXTUREFORMAT_INVALID;
    if ((desc->depth.test || desc->depth.write) && !has_depth_target) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Pipeline '%s' tests or writes depth without a depth format", name);
        return false;
    }

    if (desc->depth.test && desc->depth.compare == SDL_GPU_COMPAREOP_INVALID) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Pipeline '%s' tests depth without a compare op", name);
        return false;
    }

    return true;
}

SDL_GPUGraphicsPipeline * gpu_pipeline_create(const GpuDevice * gpu, const GpuGraphicsPipelineDesc * desc) {
    SDL_GPUDevice * device = gpu_device_handle(gpu);
    if (!device) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Cannot create pipeline '%s' without a GPU device", gpu_pipeline_name(desc));
        return NULL;
    }

    if (!gpu_pipeline_desc_valid(desc)) return NULL;

    SDL_GPUShader * vertex = shader_load(gpu, desc->vertex);
    SDL_GPUShader * fragment = shader_load(gpu, desc->fragment);
    SDL_GPUGraphicsPipeline * pipeline = NULL;

    // 0 when the name can't be attached; the pipeline still works without it
    const SDL_PropertiesID props = desc->debug_name ? SDL_CreateProperties() : 0;
    if (props) {
        SDL_SetStringProperty(props, SDL_PROP_GPU_GRAPHICSPIPELINE_CREATE_NAME_STRING, desc->debug_name);
    }

    if (vertex && fragment) {
        pipeline = SDL_CreateGPUGraphicsPipeline(device, &(SDL_GPUGraphicsPipelineCreateInfo) {
            .vertex_shader = vertex,
            .fragment_shader = fragment,
            .primitive_type = desc->primitive,
            .rasterizer_state = {
                .fill_mode = SDL_GPU_FILLMODE_FILL,
                .cull_mode = desc->cull
            },
            .depth_stencil_state = {
                .compare_op = desc->depth.compare,
                .enable_depth_test = desc->depth.test,
                .enable_depth_write = desc->depth.write
            },
            .target_info = {
                .color_target_descriptions = &(SDL_GPUColorTargetDescription) {
                    .format = desc->color_format,
                    .blend_state = desc->blend
                },
                .num_color_targets = 1,
                .depth_stencil_format = desc->depth_format,
                .has_depth_stencil_target = desc->depth_format != SDL_GPU_TEXTUREFORMAT_INVALID
            },
            .props = props
        });
        if (!pipeline) {
            SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Failed to create pipeline '%s' (%s + %s): %s",
                gpu_pipeline_name(desc), desc->vertex->name, desc->fragment->name, SDL_GetError());
        }
    }

    if (props) SDL_DestroyProperties(props);
    gpu_shader_release(gpu, &vertex);
    gpu_shader_release(gpu, &fragment);
    return pipeline;
}
