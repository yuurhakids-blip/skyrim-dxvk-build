cmake_minimum_required(VERSION 3.18)
project(skyrim-dxvk-android C CXX)
set(CMAKE_CXX_STANDARD 17)

set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)

add_subdirectory(SDL2-android)
add_subdirectory(dxvk-android)
