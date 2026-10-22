cmake_minimum_required(VERSION 3.20)
project(BulletCaster LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 17)
list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)

include(Dependencies)   # SDL3, SDL3_image, SDL3_mixer
include(Shaders)        # bc_add_shaders()
include(TargetHelpers)  # bc_enable_warnings(), bc_copy_runtime_files()

add_executable(BulletCaster)

add_subdirectory(src)   # sources and include directories

bc_enable_warnings(BulletCaster)

bc_add_shaders(BulletCaster
        SOURCES  world.vert world.frag columns.frag sprite.vert sprite.frag
        INCLUDES ${PROJECT_SOURCE_DIR}/shaders/camera.glsl
)

target_link_libraries(BulletCaster PRIVATE SDL3::SDL3 SDL3_image::SDL3_image SDL3_mixer::SDL3_mixer)

if(UNIX)
    target_link_libraries(BulletCaster PRIVATE m)  # tan, sqrt, ...
endif()

bc_copy_runtime_files(BulletCaster)