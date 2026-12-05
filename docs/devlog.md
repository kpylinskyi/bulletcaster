# Bulletcaster dev log

## CPU Raycaster 

Inspired by Black book: [Game Engine Black Book: Wolfenstein 3D](https://fabiensanglard.net/gebbwolf3d/) (Fabien Sanglard)
and help of [Lode's Computer Graphics Tutorial](https://lodev.org/cgtutor/raycasting.html) guide.

The first renderer was a classic Wolf3D-style
raycaster on the CPU: one DDA ray per screen column, textured wall slices,
floor and ceiling, then sprites sorted by distance and clipped against a
per-column z-buffer. Every pixel was written into an RGBA32 buffer and streamed
into an `SDL_Renderer` texture each frame. That works, but FPS was pretty low...

## Moving to a GPU renderer

FPS was pretty slow... So @takiido started moving render to GPU side.

The renderer moved to SDL_GPU (Vulkan, Metal, D3D12):

- **Column pass:** `columns.frag` casts the wall ray for each screen column and
  writes its wall hit into a 1-pixel-high R32G32B32A32_FLOAT texture, one texel per column. It runs in its own render
  pass, before the scene.
- **World pass:** a fullscreen triangle; `world.frag` reads the column texture
  to draw walls, and draws floor and ceiling per pixel. It writes linear depth
  (distance / 256) with compare ALWAYS.
- **Sprite pass:** instanced quads, one `SpriteInstance` per sprite from a
  storage buffer, depth-tested LESS against the walls. That replaces the CPU
  z-buffer and the distance sort.
- **Textures:** tiles and sprites become two 2D array textures, one layer per id.
- **Shaders** are written in GLSL and compiled at build time (SPIR-V, or MSL
  on macOS).

The GPU version FPS is much better, but the code around it had grown file-static wrappers,
duplicated upload code and literal binding numbers.

## Cleanup and shared contracts

The C code and the shaders agreed on binding slots, resource counts and struct
layouts only by repeating numbers. `transfer.c` was an uncompiled copy of `gpu.c`.

- Deleted `transfer.c` / `transfer.h`.
- `shaders/shared/bindings.h`: one header for both sides with descriptor sets,
  binding slots, per-pass resource counts and vertex counts (`BC_*`). The C
  passes use it instead of literal numbers.
- `private/render/gpu_types.h`: `CameraUniforms` (std140) and `SpriteInstance`
  (std430) with `_Static_assert` size checks, so a layout mismatch with the
  shaders fails the build instead of rendering garbage.
- Decided that camera roll and shear go into a camera shake effect.

This gives us a single source of truth for bindings, layouts and shaders.

## Explicit GPU device

Every module fetched the SDL device through `video_internal_get_device()` and
kept its own globals. The depth format, samplers and the shader folder were
decided in several places, and teardown waited for the GPU more than once.


- `GpuDevice` (opaque, `gpu_device.h`) owns the SDL device, the shader target
  (format, file extension, entry point), the shader folder, the depth format
  (picked once: D32 float, then D24, then D16) and a sampler cache indexed by
  `GpuSamplerKind`.
- The device is passed explicitly from `renderer_3d_init` into scene, textures
  and passes.
- `SDL_WaitForGPUIdle` happens once, in `gpu_device_destroy`.
- NULL-safe release helpers (`gpu_texture_release(gpu, &texture)`) clear the
  caller's pointer, so a double release is harmless.
- Debug names on every texture, buffer and pipeline, and debug groups around
  each pass, so captures in RenderDoc or Xcode are readable.

Only `gpu_device.c` creates, destroys or waits on the device; every other module
receives it from its caller.

## Shader and pipeline descriptors

Shaders guessed their stage from the file name, pipelines took long parameter
lists, and passes included `scene.h` to learn the color format.

- `GpuShaderDesc` with an explicit stage and resource counts. The
  `.vert` / `.frag` suffix only double-checks the stage, because
  `SDL_GPU_SHADERSTAGE_VERTEX` is 0.
- `GpuGraphicsPipelineDesc` and `GpuDepthState` with `gpu_pipeline_create`,
  which validates the description and names the pipeline.
- `PassTargetFormats`: the scene reports its color and depth formats, and
  `renderer_3d.c` hands them to the passes, so dependencies only point from
  scene to passes.
- Every pipeline states its cull, blend and depth state explicitly, with a
  one-line reason.


## Batched GPU uploads

Every upload built its own path to the GPU. At load time the tile array, the
sprite array and the world map each created a transfer buffer, acquired a
command buffer, opened a copy pass and submitted it. Every frame the sprite
pass mapped its own transfer buffer and opened its own copy pass. Each copy
pass and submit has a fixed CPU and driver cost, and the logic for staging
memory (cycling, alignment, running out of space) was copied into every caller.

`GpuUploader` (`private/render/gpu/gpu_upload.h`) is a linear allocator over
one transfer buffer:

- `begin` maps the buffer with `cycle = true`. If the GPU still reads the
  previous batch, SDL hands out fresh memory, so SDL's cycling does the job
  of a ring of per-frame staging buffers and no fences are needed.
- `alloc_buffer` / `alloc_texture` return a pointer to write into and record
  a copy. Buffers align to 16 bytes, textures to 512 (D3D12's texture copy
  placement). One texture allocation covers all its layers, so 64 pending
  copies are enough; `flush` expands it into one copy per layer.
- `flush` unmaps and records every copy in one copy pass in the caller's
  command buffer. It never submits.

Two uploaders with different sizes: a 4 MB one for the load batch, destroyed
after the submit, and a 64 KB one owned by the scene for per-frame data.
Passes split into prepare (write into the uploader) and record (draw inside
the render pass), because copies cannot happen inside a render pass.
