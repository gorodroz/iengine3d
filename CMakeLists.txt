cmake_minimum_required(VERSION 3.16)
project(iengine3d LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- SDL2 paths ---
set(SDL2_PATH "X:/SDL2-2.28.5")
set(SDL2_INCLUDE_DIR "${SDL2_PATH}/include")
set(SDL2_LIB_DIR "${SDL2_PATH}/lib/x64")   # для 64-біт

include_directories(${SDL2_INCLUDE_DIR})
link_directories(${SDL2_LIB_DIR})

# --- Source files ---
add_executable(iengine3d main.cpp)

# --- Link SDL2 ---
target_link_libraries(iengine3d SDL2.lib SDL2main.lib)
