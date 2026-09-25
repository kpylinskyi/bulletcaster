cmake_minimum_required(VERSION 3.20)

project(BulletCaster LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# skip building tests and examples
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)

# fetch SDL3
FetchContent_Declare(
        SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-3.4.14
        GIT_SHALLOW TRUE
)

# make SDL3 available
FetchContent_MakeAvailable(SDL3)

set(GAME_SRC src)
set(GAME_INCL include)

add_executable(BulletCaster
        ${GAME_SRC}/main.c
        ${GAME_SRC}/input.c
        ${GAME_SRC}/video.c
        ${GAME_SRC}/map.c
        ${GAME_SRC}/player.c
        ${GAME_SRC}/raycast.c
        ${GAME_SRC}/time.c
        ${GAME_SRC}/texture.c
)

target_include_directories(BulletCaster
    PRIVATE
    ${PROJECT_SOURCE_DIR}/${GAME_INCL}
)

target_compile_options(BulletCaster PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
)

target_link_libraries(BulletCaster PRIVATE SDL3::SDL3)

if(WIN32)
    add_custom_command(TARGET BulletCaster POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3>
            $<TARGET_FILE_DIR:BulletCaster>
    )
endif()
