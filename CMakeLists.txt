cmake_minimum_required(VERSION 3.20)

project(BulletCaster LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(BC_SRC prod/src)
set(BC_INCL prod/include)

add_executable(BulletCaster
    ${BC_SRC}/main.c
)

target_include_directories(BulletCaster
    PRIVATE
    ${PROJECT_SOURCE_DIR}/${BC_INCL}
)
