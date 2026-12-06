cmake_minimum_required(VERSION 3.20)
project(simpaint LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)
find_package(Dawn REQUIRED)

add_executable(simpaint main.cpp)

target_link_libraries(simpaint dawn::webgpu_dawn)