# GLSL -> SPIR-V (Vulkan: Linux/Windows) or GLSL -> SPIR-V -> MSL (Metal: macOS)
include(FetchContent)

if(APPLE)
    set(_fmt_default MSL)
else()
    set(_fmt_default SPIRV)
endif()

set(GAME_SHADER_FORMAT ${_fmt_default} CACHE STRING "Shader format to ship: SPIRV (Vulkan) or MSL (Metal)")
set_property(CACHE GAME_SHADER_FORMAT PROPERTY STRINGS SPIRV MSL)

if(NOT GAME_SHADER_FORMAT MATCHES "^(SPIRV|MSL)$")
    message(FATAL_ERROR "GAME_SHADER_FORMAT must be SPIRV or MSL, got '${GAME_SHADER_FORMAT}'")
endif()

message(STATUS "Shader format: ${GAME_SHADER_FORMAT}")

option(GAME_SHADERCROSS_DXC "Build shadercross with DXC (HLSL/DXIL, huge LLVM build)" OFF)

# GLSL compiler: glslc, glslangValidator, or build glslang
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
    FetchContent_Declare(glslang
            GIT_REPOSITORY https://github.com/KhronosGroup/glslang.git
            GIT_TAG 15.4.0
            GIT_SHALLOW TRUE)

    # Build tool only: keep it static (shared glslang fails on MinGW with dllimport errors)
    set(BUILD_SHARED_LIBS OFF)
    FetchContent_MakeAvailable(glslang)
    unset(BUILD_SHARED_LIBS)

    # MinGW: drop glslang's -static (static winpthread misses __intrinsic_setjmpex)
    if(MINGW AND TARGET glslang-standalone)
        get_target_property(_glslang_link_options glslang-standalone LINK_OPTIONS)
        if(_glslang_link_options)
            list(REMOVE_ITEM _glslang_link_options -static)
            set_target_properties(glslang-standalone PROPERTIES LINK_OPTIONS "${_glslang_link_options}")
        endif()
    endif()

    set(SHADER_COMPILER $<TARGET_FILE:glslang-standalone>)
    set(SHADER_COMPILER_ARGS -V --target-env vulkan1.0)
    set(SHADER_COMPILER_DEPENDS glslang-standalone)
endif()

# shadercross (SPIR-V -> MSL), only needed for Metal
if(GAME_SHADER_FORMAT STREQUAL "MSL")
    find_program(SHADERCROSS_EXECUTABLE shadercross)
    if(SHADERCROSS_EXECUTABLE)
        set(SHADERCROSS ${SHADERCROSS_EXECUTABLE})
    else()
        message(STATUS "No shadercross found, building SDL_shadercross")
        set(SDLSHADERCROSS_VENDORED ON CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_DXC ${GAME_SHADERCROSS_DXC} CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_CLI ON CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_SHARED OFF CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_STATIC ON CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_SPIRVCROSS_SHARED OFF CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_INSTALL OFF CACHE BOOL "" FORCE)
        set(SDLSHADERCROSS_TESTS OFF CACHE BOOL "" FORCE)

        set(_sc_submodules external/SPIRV-Cross external/SPIRV-Headers external/SPIRV-Tools)
        set(_sc_patch "")
        if(GAME_SHADERCROSS_DXC)
            list(APPEND _sc_submodules external/DirectXShaderCompiler)
        else()
            # This commit checks for DXC even when it is off; an empty stub satisfies it.
            set(_sc_patch PATCH_COMMAND ${CMAKE_COMMAND} -E make_directory external/DirectXShaderCompiler
                    COMMAND ${CMAKE_COMMAND} -E touch external/DirectXShaderCompiler/CMakeLists.txt)
        endif()

        FetchContent_Declare(SDL3_shadercross
                GIT_REPOSITORY https://github.com/libsdl-org/SDL_shadercross.git
                GIT_TAG 1ff05bec573988a98ef9e0260b4da44f512b8367
                GIT_SUBMODULES ${_sc_submodules}
                ${_sc_patch})
        FetchContent_MakeAvailable(SDL3_shadercross)

        set(SHADERCROSS $<TARGET_FILE:shadercross>)
        set(SHADERCROSS_DEPENDS shadercross)
    endif()
    set(SHADER_SPIRV_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders-spirv)
endif()

get_property(_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(_multi_config)
    set(SHADER_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/shaders)
else()
    set(SHADER_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
endif()

# bc_add_shaders(<target> SOURCES a.vert a.frag ... [INCLUDES shared.glsl ...])
function(bc_add_shaders target)
    cmake_parse_arguments(ARG "" "" "SOURCES;INCLUDES" ${ARGN})
    set(binaries "")

    foreach(shader ${ARG_SOURCES})
        set(shader_source ${PROJECT_SOURCE_DIR}/shaders/${shader})

        if(GAME_SHADER_FORMAT STREQUAL "MSL")
            set(shader_spirv ${SHADER_SPIRV_DIR}/${shader}.spv)
            set(shader_binary ${SHADER_OUTPUT_DIR}/${shader}.msl)
            if(shader MATCHES "\\.vert$")
                set(stage vertex)
            else()
                set(stage fragment)
            endif()

            add_custom_command(
                    OUTPUT ${shader_spirv}
                    COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADER_SPIRV_DIR}
                    COMMAND ${SHADER_COMPILER} ${SHADER_COMPILER_ARGS} -o ${shader_spirv} ${shader_source}
                    DEPENDS ${shader_source} ${ARG_INCLUDES} ${SHADER_COMPILER_DEPENDS}
                    COMMENT "Compiling shader ${shader}"
                    VERBATIM)
            add_custom_command(
                    OUTPUT ${shader_binary}
                    COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADER_OUTPUT_DIR}
                    COMMAND ${CMAKE_COMMAND} -E rm -f ${SHADER_OUTPUT_DIR}/${shader}.spv
                    COMMAND ${SHADERCROSS} ${shader_spirv} -s SPIRV -d MSL -t ${stage} -e main -o ${shader_binary}
                    DEPENDS ${shader_spirv} ${SHADERCROSS_DEPENDS}
                    COMMENT "Translating shader ${shader} to MSL"
                    VERBATIM)
        else()
            set(shader_binary ${SHADER_OUTPUT_DIR}/${shader}.spv)
            add_custom_command(
                    OUTPUT ${shader_binary}
                    COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADER_OUTPUT_DIR}
                    COMMAND ${CMAKE_COMMAND} -E rm -f ${SHADER_OUTPUT_DIR}/${shader}.msl
                    COMMAND ${SHADER_COMPILER} ${SHADER_COMPILER_ARGS} -o ${shader_binary} ${shader_source}
                    DEPENDS ${shader_source} ${ARG_INCLUDES} ${SHADER_COMPILER_DEPENDS}
                    COMMENT "Compiling shader ${shader}"
                    VERBATIM)
        endif()
        list(APPEND binaries ${shader_binary})
    endforeach()

    if(GAME_SHADER_FORMAT STREQUAL "MSL")
        target_compile_definitions(${target} PRIVATE GAME_SHADER_FORMAT_MSL)
    endif()

    add_custom_target(${target}Shaders DEPENDS ${binaries})
    add_dependencies(${target} ${target}Shaders)
endfunction()