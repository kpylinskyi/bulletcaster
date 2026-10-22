#ifndef BULLETCASTER_SHADER_H
#define BULLETCASTER_SHADER_H

#include <SDL3/SDL_gpu.h>

#include "render/gpu/gpu_device.h"

/*
 * One compiled shader and the resources it binds. The counts must match the shader exactly;
 * take them from bindings.h. Format, entry point and folder come from the GpuDevice.
 */

typedef struct GpuShaderDesc {
    const char * name;                  // file name without extension, e.g. "world.frag"
    SDL_GPUShaderStage stage;           // must agree with the .vert / .frag suffix of name
    Uint32 samplers;                    // sampled textures (texture + sampler pairs)
    Uint32 storage_textures;            // read-only storage textures
    Uint32 storage_buffers;             // read-only storage buffers
    Uint32 uniform_buffers;             // uniform buffer slots
} GpuShaderDesc;

// loads <shader_dir>/<name>.<spv|msl> for the device's shader format
SDL_GPUShader *shader_load(const GpuDevice *gpu, const GpuShaderDesc * desc);

#endif //BULLETCASTER_SHADER_H
