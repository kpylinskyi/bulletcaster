//
// Created by Kyrylo Pylinskyi on 22/10/2026.
//

#ifndef BULLETCASTER_GPU_PIPELINE_H
#define BULLETCASTER_GPU_PIPELINE_H

#include <stdbool.h>
#include <SDL3/SDL_gpu.h>

#include "render/gpu/shader.h"

/*
 * Depth test and write for one pipeline. Both must stay off when the pipeline
 * has no depth target; compare is required whenever test is on (0 is INVALID).
 */

typedef struct GpuDepthState {
    bool test;                              // compare against the depth target
    bool write;                             // write this draw's depth (SDL only writes while test is on)
    SDL_GPUCompareOp compare;               // required when test is true
} GpuDepthState;

/*
 * Graphics pipeline descriptor. Zero-initialised fields fall back to sane defaults:
 * triangle list, no culling, opaque (no blending), no depth target.
 */

typedef struct GpuGraphicsPipelineDesc {
    const GpuShaderDesc * vertex;
    const GpuShaderDesc * fragment;
    SDL_GPUPrimitiveType primitive;         // 0 = triangle list
    SDL_GPUCullMode cull;                   // 0 = none
    SDL_GPUTextureFormat color_format;      // required: the render target's format
    SDL_GPUColorTargetBlendState blend;     // zero = opaque
    SDL_GPUTextureFormat depth_format;      // INVALID = no depth target
    GpuDepthState depth;
    const char * debug_name;                // logs and capture tools, may be NULL
} GpuGraphicsPipelineDesc;

/*
 * Load both shaders, create the pipeline and release the shaders again.
 * Returns NULL and logs debug_name on failure; release with gpu_pipeline_release.
 */

SDL_GPUGraphicsPipeline * gpu_pipeline_create(const GpuDevice * gpu, const GpuGraphicsPipelineDesc * desc);

#endif //BULLETCASTER_GPU_PIPELINE_H
