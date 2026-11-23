cmake_minimum_required(VERSION 3.16)
project(SupermarketRush CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Picks up every .h/.cpp under src/, so new files need no edit here.
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.h)
add_executable(SupermarketRush ${SOURCES})
