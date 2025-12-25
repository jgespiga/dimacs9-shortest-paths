cmake_minimum_required(VERSION 3.16)

project(parte2 LANGUAGES CXX)


add_executable(parte-2
    src/main.cpp
    src/graph.cpp
    src/engine.cpp
)

target_include_directories(parte-2 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(parte-2 PRIVATE cxx_std_23)

target_compile_options(parte-2 PRIVATE
    -Wall -Wextra -Wpedantic -Wshadow
)

target_compile_options(parte-2 PRIVATE
    $<$<CONFIG:Release>:-O3 -DNDEBUG>
    $<$<CONFIG:RelWithDebInfo>:-O3 -g>
    $<$<CONFIG:Debug>:-O0 -g>
)