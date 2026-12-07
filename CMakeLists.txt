#Project Setup
cmake_minimum_required(VERSION 3.20)
project(simpaint LANGUAGES CXX)

#Declarations
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(DAWN_DLLS "C:/dev/dawn/out/Debug/d3dcompiler_47.dll" CACHE STRING "DLLs to copy next to the exe")

#Dependencies
find_package(Threads REQUIRED)
find_package(Dawn REQUIRED)

include(FetchContent)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4)
FetchContent_MakeAvailable(glfw)

#Executable
add_executable(simpaint src/main.cpp src/gpu.cpp)

#Configurations
target_link_libraries(simpaint dawn::webgpu_dawn glfw)

#Post Build Commands
add_custom_command(TARGET simpaint POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${DAWN_DLLS}
        $<TARGET_FILE_DIR:simpaint>)