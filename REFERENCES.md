# References

Learning resources behind Bulletcaster, grouped by topic.

## Raycasting

- [Raycasting Walls](https://lodev.org/cgtutor/raycasting.html)
- [Raycasting Floor and Ceiling](https://lodev.org/cgtutor/raycasting2.html)
- [Raycasting Sprites](https://lodev.org/cgtutor/raycasting3.html)
- [Raycasting Doors](https://lodev.org/cgtutor/raycasting4.html)
- [A Fast Voxel Traversal Algorithm for Ray Tracing](https://www.eecs.yorku.ca/~amana/research/grid.pdf)

## Black Books

- [Game Engine Black Book: Wolfenstein 3D](https://fabiensanglard.net/gebbwolf3d/) (Fabien Sanglard)
- [Game Engine Black Book: DOOM](https://fabiensanglard.net/gebbdoom/) (Fabien Sanglard)

## How GPUs work

- [Render Hell 2.0](https://simonschreibt.de/gat/renderhell/) (Simon Schreibt)
- [Life of a triangle: NVIDIA's logical pipeline](https://developer.nvidia.com/content/life-triangle-nvidias-logical-pipeline)
- [A trip through the Graphics Pipeline 2011](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/) (Fabian Giesen)
- [Real-Time Rendering, 4th edition](https://www.routledge.com/Real-Time-Rendering/Fourth-Edition/p/book/9781138627000) (book)

## SDL_GPU

### Documentation

- [SDL3 GPU category](https://wiki.libsdl.org/SDL3/CategoryGPU)
- [SDL_MapGPUTransferBuffer](https://wiki.libsdl.org/SDL3/SDL_MapGPUTransferBuffer)
- [SDL_UploadToGPUBuffer](https://wiki.libsdl.org/SDL3/SDL_UploadToGPUBuffer)
- [SDL_UploadToGPUTexture](https://wiki.libsdl.org/SDL3/SDL_UploadToGPUTexture)
- [SDL_GPUTextureTransferInfo](https://wiki.libsdl.org/SDL3/SDL_GPUTextureTransferInfo)
- [SDL_GPUTextureRegion](https://wiki.libsdl.org/SDL3/SDL_GPUTextureRegion)
- [SDL_SubmitGPUCommandBufferAndAcquireFence](https://wiki.libsdl.org/SDL3/SDL_SubmitGPUCommandBufferAndAcquireFence)
- [SDL_WaitForGPUFences](https://wiki.libsdl.org/SDL3/SDL_WaitForGPUFences)
- [SDL_WaitAndAcquireGPUSwapchainTexture](https://wiki.libsdl.org/SDL3/SDL_WaitAndAcquireGPUSwapchainTexture)
- [SDL_SetGPUAllowedFramesInFlight](https://wiki.libsdl.org/SDL3/SDL_SetGPUAllowedFramesInFlight)
- [SDL_BlitGPUTexture](https://wiki.libsdl.org/SDL3/SDL_BlitGPUTexture)

### Articles and examples

- [SDL GPU API Concepts: Data Transfer and Cycling](https://moonside.games/posts/sdl-gpu-concepts-cycling/) (Moonside)
- [SDL GPU API Concepts: Sprite Batcher](https://moonside.games/posts/sdl-gpu-sprite-batcher/) (Moonside)
- [SDL_gpu_examples](https://github.com/TheSpydog/SDL_gpu_examples)
- [Vulkan guide: command buffers](https://vkguide.dev/docs/new_chapter_1/vulkan_commands_code/)

## Shaders and GPU data layout

- [The Book of Shaders](https://thebookofshaders.com/)
- [Shader Memory Layout](https://docs.vulkan.org/guide/latest/shader_memory_layout.html) (Khronos Vulkan Guide)
- [Layers All The Way Down: shader compilation](https://moonside.games/posts/layers-all-the-way-down/) (Moonside)
- [Introducing SDL_shadercross](https://moonside.games/posts/introducing-sdl-shadercross/) (Moonside)

## Depth

- [LearnOpenGL: Depth testing](https://learnopengl.com/Advanced-OpenGL/Depth-testing)
- [Depth Precision Visualized](https://www.reedbeta.com/blog/depth-precision-visualized/) (Nathan Reed)
- [Reading list on Z-buffer precision](https://lousodrome.net/blog/light/tag/precision/)

## Uploads, staging and frames in flight

- [Frames in flight](https://docs.vulkan.org/tutorial/latest/03_Drawing_a_triangle/03_Drawing/03_Frames_in_flight.html) (Khronos Vulkan Tutorial)
- [vkguide: double buffering](https://vkguide.dev/docs/chapter-4/double_buffering/)
- [Fence-Based Resource Management](https://learn.microsoft.com/en-us/windows/win32/direct3d12/fence-based-resource-management) (Microsoft, D3D12)
- [Memory Allocation Strategies, part 2: linear allocator](https://gingerbill.org/article/2019/02/08/memory-allocation-strategies-002) (gingerBill)
- [Yet another blog explaining Vulkan synchronization](https://themaister.net/blog/2019/08/) (Themaister)

## Engine architecture and API design

- [Handles are the better pointers](https://floooh.github.io/2018/06/17/handles-vs-pointers.html) (Andre Weissflog)
- [sokol](https://github.com/floooh/sokol)
- [Data-Oriented Design and C++](https://isocpp.org/blog/2015/01/cppcon-2014-data-oriented-design-and-c-mike-acton) (Mike Acton, CppCon 2014)
- [Data-Oriented Design](https://dataorienteddesign.com/dodbook/) (Richard Fabian)
- [FrameGraph: Extensible Rendering Architecture in Frostbite](https://www.slideshare.net/DICEStudio/framegraph-extensible-rendering-architecture-in-frostbite) (GDC 2017)
- [Game Engine Architecture, 3rd edition](https://www.taylorfrancis.com/books/9781138035454) (Jason Gregory, book)

## Presenting and overlays

- [LearnOpenGL: Transformations](https://learnopengl.com/Getting-started/Transformations)
- [Dear ImGui](https://github.com/ocornut/imgui)

## Debugging and profiling

- [Metal debugger](https://developer.apple.com/documentation/xcode/metal-debugger) (Apple)
- [Capturing a Metal workload in Xcode](https://developer.apple.com/documentation/xcode/capturing-a-metal-workload-in-xcode) (Apple)
- [RenderDoc quick start](https://renderdoc.org/docs/getting_started/quick_start.html)
- [Tracy profiler](https://github.com/wolfpld/tracy)

## Software rendering

- [Computer Graphics from Scratch](https://gabrielgambetta.com/computer-graphics-from-scratch/) (Gabriel Gambetta)
- [tinyrenderer](https://github.com/ssloy/tinyrenderer) (Dmitry Sokolov)
- [SwiftShader](https://swiftshader.googlesource.com/SwiftShader/+show/HEAD/README.md) (Google)
- [Mesa's lavapipe exposes Vulkan 1.3](https://www.khronos.org/news/archives/mesas-cpu-based-software-vulkan-driver-now-exposes-vulkan-1.3) (Khronos news)

## C

- [Modern C, 3rd edition](https://manning.com/books/modern-c-third-edition) (Jens Gustedt, book)
- [Effective C, 2nd edition](https://www.oreilly.com/library/view/effective-c-2nd/9781098182496/) (Robert C. Seacord, book)
- [C Interfaces and Implementations](https://www.pearson.com/store/en-us/p/c-interfaces-and-implementations-techniques-for-creating-reusable-software/P200000009004/9780201498417) (David R. Hanson, book)
- [The C Programming Language, 2nd edition](https://cs.princeton.edu/~bwk/cbook.html) (Brian Kernighan, Dennis Ritchie, book)

## C++

- [A Tour of C++, 3rd edition](https://www.pearson.com/en-us/subject-catalog/p/tour-of-c-a/P200000002116) (Bjarne Stroustrup, book)

## Math

- [Essence of Linear Algebra](https://www.3blue1brown.com/lessons/eola-preview) (3Blue1Brown)
- [Ray Tracing in One Weekend](https://raytracing.github.io/books/RayTracingInOneWeekend.html)
