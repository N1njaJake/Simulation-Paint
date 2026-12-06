cmake_minimum_required(VERSION 3.20)
project(simpaint LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)
find_package(Dawn REQUIRED)

add_executable(simpaint src/main.cpp src/gpu.cpp)

target_link_libraries(simpaint dawn::webgpu_dawn)

set(DAWN_DLLS "C:/dev/dawn/out/Debug/d3dcompiler_47.dll" CACHE STRING "DLLs to copy next to the exe")

add_custom_command(TARGET simpaint POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${DAWN_DLLS}
        $<TARGET_FILE_DIR:simpaint>)