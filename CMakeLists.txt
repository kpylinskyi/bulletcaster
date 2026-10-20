cmake_minimum_required(VERSION 3.20)

project(BulletCaster LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_C_STANDARD 17)

include(FetchContent)

# skip building tests and examples
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
# skip building shared and static libs
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)

# fetch SDL3
FetchContent_Declare(
        SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-3.4.16
        GIT_SHALLOW TRUE
)

# make SDL3 available
FetchContent_MakeAvailable(SDL3)

FetchContent_Declare(
        SDL3_image
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
        GIT_TAG release-3.4.6
        GIT_SHALLOW TRUE
)

# make SDL3 Image available
FetchContent_MakeAvailable(SDL3_image)

FetchContent_Declare(
        SDL3_mixer
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
        GIT_TAG release-3.2.4
        GIT_SHALLOW TRUE
)

# make SDL3 Mixer available
FetchContent_MakeAvailable(SDL3_mixer)

set(GAME_SRC src)
set(GAME_INCL include)
set(GAME_PRIVATE private)

add_executable(BulletCaster
        ${GAME_SRC}/main.c
        ${GAME_SRC}/audio/audio.c
        ${GAME_SRC}/audio/audio_catalog.c
        ${GAME_SRC}/audio/audio_effects_footstep.c
        ${GAME_SRC}/core/clock.c
        ${GAME_SRC}/core/metrics.c
        ${GAME_SRC}/core/rand.c
        ${GAME_SRC}/input/input.c
        ${GAME_SRC}/player/player.c
        ${GAME_SRC}/player/player_movement.c
        ${GAME_SRC}/player/player_view.c
        ${GAME_SRC}/render/metrics_overlay.c
        ${GAME_SRC}/render/raycast.c
        ${GAME_SRC}/render/shader.c
        ${GAME_SRC}/render/texture.c
        ${GAME_SRC}/render/video.c
        ${GAME_SRC}/world/world.c
        ${GAME_SRC}/world/tile.c
        ${GAME_SRC}/world/sprite.c
)

target_include_directories(BulletCaster
    PRIVATE
    ${PROJECT_SOURCE_DIR}/${GAME_INCL}
    ${PROJECT_SOURCE_DIR}/${GAME_PRIVATE}
)

if(NOT MSVC)
    target_compile_options(BulletCaster PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wshadow
    )
else()
    target_compile_options(BulletCaster PRIVATE /W4)
endif()

# Write shaders into SPIR-V for Linux/Windows (Vulkan) or MSL for Apple Silicon (Metal)
if(APPLE)
    set(GAME_SHADER_FORMAT_DEFAULT MSL)
else()
    set(GAME_SHADER_FORMAT_DEFAULT SPIRV)
endif()
set(GAME_SHADER_FORMAT ${GAME_SHADER_FORMAT_DEFAULT} CACHE STRING "Shader format to ship: SPIRV (Vulkan) or MSL (Metal)")
set_property(CACHE GAME_SHADER_FORMAT PROPERTY STRINGS SPIRV MSL)

if(NOT GAME_SHADER_FORMAT MATCHES "^(SPIRV|MSL)$")
    message(FATAL_ERROR "GAME_SHADER_FORMAT must be SPIRV or MSL, got '${GAME_SHADER_FORMAT}'")
endif()
message(STATUS "Shader format: ${GAME_SHADER_FORMAT}")

find_program(GLSLC_EXECUTABLE glslc)
find_program(GLSLANG_EXECUTABLE NAMES glslangValidator glslang)

if(GLSLC_EXECUTABLE)
    set(SHADER_COMPILER ${GLSLC_EXECUTABLE})
    set(SHADER_COMPILER_ARGS --target-env=vulkan1.0 -O)
elseif(GLSLANG_EXECUTABLE)
    set(SHADER_COMPILER ${GLSLANG_EXECUTABLE})
    set(SHADER_COMPILER_ARGS -V --target-env vulkan1.0)
else()
    message(STATUS "No glslc / glslangValidator found, building glslang")

    set(ENABLE_OPT OFF CACHE BOOL "" FORCE)
    set(ENABLE_HLSL OFF CACHE BOOL "" FORCE)
    set(ENABLE_SPVREMAPPER OFF CACHE BOOL "" FORCE)
    set(ENABLE_GLSLANG_BINARIES ON CACHE BOOL "" FORCE)
    set(GLSLANG_TESTS OFF CACHE BOOL "" FORCE)
    set(GLSLANG_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
            glslang
            GIT_REPOSITORY https://github.com/KhronosGroup/glslang.git
            GIT_TAG 15.4.0
            GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(glslang)

    set(SHADER_COMPILER $<TARGET_FILE:glslang-standalone>)
    set(SHADER_COMPILER_ARGS -V --target-env vulkan1.0)
    set(SHADER_COMPILER_DEPENDS glslang-standalone)
endif()

# SDL_shadercross remaps SPIR-V descriptor sets to the buffer / texture slots SDL's Metal backend expects
if(GAME_SHADER_FORMAT STREQUAL "MSL")
    find_program(SHADERCROSS_EXECUTABLE shadercross)

    if(SHADERCROSS_EXECUTABLE)
        set(SHADERCROSS ${SHADERCROSS_EXECUTABLE})
    else()
        message(STATUS "No shadercross found, building SDL_shadercross")

        set(SDLSHADERCROSS_VENDORED ON CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_DXC OFF CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_CLI ON CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_SHARED OFF CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_STATIC ON CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_SPIRVCROSS_SHARED OFF CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_INSTALL OFF CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_TESTS OFF CACHE BOOL "" FORCE)

        # DXC off, skip retarded DirectXShaderCompiler
        FetchContent_Declare(
                SDL3_shadercross
                GIT_REPOSITORY https://github.com/libsdl-org/SDL_shadercross.git
                GIT_TAG 1ff05bec573988a98ef9e0260b4da44f512b8367
                GIT_SUBMODULES
                    external/SPIRV-Cross
                    external/SPIRV-Headers
                    external/SPIRV-Tools
                    external/DirectXShaderCompiler
        )
        FetchContent_MakeAvailable(SDL3_shadercross)

        set(SHADERCROSS $<TARGET_FILE:shadercross>)
        set(SHADERCROSS_DEPENDS shadercross)
    endif()

    set(SHADER_SPIRV_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders-spirv)
endif()

get_property(GAME_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(GAME_MULTI_CONFIG)
    set(SHADER_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/shaders)
else()
    set(SHADER_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
endif()

set(GAME_SHADERS
        world.vert
        world.frag
        sprite.vert
        sprite.frag
)
set(GAME_SHADER_INCLUDES ${PROJECT_SOURCE_DIR}/shaders/camera.glsl)

foreach(shader ${GAME_SHADERS})
    set(shader_source ${PROJECT_SOURCE_DIR}/shaders/${shader})

    if(GAME_SHADER_FORMAT STREQUAL "MSL")
        # dont keep garbage spirv files for metal builld
        set(shader_spirv ${SHADER_SPIRV_DIR}/${shader}.spv)
        set(shader_binary ${SHADER_OUTPUT_DIR}/${shader}.msl)

        if(shader MATCHES "\\.vert$")
            set(shader_stage vertex)
        else()
            set(shader_stage fragment)
        endif()

        add_custom_command(
                OUTPUT ${shader_spirv}
                COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADER_SPIRV_DIR}
                COMMAND ${SHADER_COMPILER} ${SHADER_COMPILER_ARGS} -o ${shader_spirv} ${shader_source}
                DEPENDS ${shader_source} ${GAME_SHADER_INCLUDES} ${SHADER_COMPILER_DEPENDS}
                COMMENT "Compiling shader ${shader}"
                VERBATIM
        )
        add_custom_command(
                OUTPUT ${shader_binary}
                COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADER_OUTPUT_DIR}
                COMMAND ${CMAKE_COMMAND} -E rm -f ${SHADER_OUTPUT_DIR}/${shader}.spv
                COMMAND ${SHADERCROSS} ${shader_spirv} -s SPIRV -d MSL -t ${shader_stage} -e main -o ${shader_binary}
                DEPENDS ${shader_spirv} ${SHADERCROSS_DEPENDS}
                COMMENT "Translating shader ${shader} to MSL"
                VERBATIM
        )
    else()
        set(shader_binary ${SHADER_OUTPUT_DIR}/${shader}.spv)

        add_custom_command(
                OUTPUT ${shader_binary}
                COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADER_OUTPUT_DIR}
                COMMAND ${CMAKE_COMMAND} -E rm -f ${SHADER_OUTPUT_DIR}/${shader}.msl
                COMMAND ${SHADER_COMPILER} ${SHADER_COMPILER_ARGS} -o ${shader_binary} ${shader_source}
                DEPENDS ${shader_source} ${GAME_SHADER_INCLUDES} ${SHADER_COMPILER_DEPENDS}
                COMMENT "Compiling shader ${shader}"
                VERBATIM
        )
    endif()

    list(APPEND GAME_SHADER_BINARIES ${shader_binary})
endforeach()

if(GAME_SHADER_FORMAT STREQUAL "MSL")
    target_compile_definitions(BulletCaster PRIVATE GAME_SHADER_FORMAT_MSL)
endif()

add_custom_target(BulletCasterShaders DEPENDS ${GAME_SHADER_BINARIES})
add_dependencies(BulletCaster BulletCasterShaders)

target_link_libraries(BulletCaster PRIVATE SDL3::SDL3 SDL3_image::SDL3_image SDL3_mixer::SDL3_mixer)

# link libm for math functions (tan, sqrt, ...)
if(UNIX)
    target_link_libraries(BulletCaster PRIVATE m)
endif()

if(WIN32)
    add_custom_command(TARGET BulletCaster POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3>
            $<TARGET_FILE:SDL3_image::SDL3_image>
            $<TARGET_FILE:SDL3_mixer::SDL3_mixer>
            $<TARGET_FILE_DIR:BulletCaster>
    )
endif()

add_custom_command(TARGET BulletCaster POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${PROJECT_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:BulletCaster>/assets
)