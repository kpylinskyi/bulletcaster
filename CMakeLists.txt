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
        ${GAME_SRC}/render/framebuffer.c
        ${GAME_SRC}/render/metrics_overlay.c
        ${GAME_SRC}/render/raycast.c
        ${GAME_SRC}/render/texture.c
        ${GAME_SRC}/render/video.c
        ${GAME_SRC}/render/video_effects.c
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