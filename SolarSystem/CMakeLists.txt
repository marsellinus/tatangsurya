cmake_minimum_required(VERSION 3.10)
project(SolarSystem)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)

find_package(PkgConfig REQUIRED)
pkg_search_module(GLFW REQUIRED glfw3)
pkg_search_module(GLM REQUIRED glm)

include_directories(include)
if (GLFW_FOUND)
    include_directories(${GLFW_INCLUDE_DIRS})
endif()
if (GLM_FOUND)
    include_directories(${GLM_INCLUDE_DIRS})
endif()

file(GLOB IMGUI_SOURCES "lib/imgui/*.cpp" "lib/imgui/backends/imgui_impl_glfw.cpp" "lib/imgui/backends/imgui_impl_opengl3.cpp")

add_executable(SolarSystem 
    src/main.cpp 
    src/shader.cpp 
    src/camera.cpp 
    src/sphere.cpp 
    src/gl.c
    ${IMGUI_SOURCES}
)

target_include_directories(SolarSystem PRIVATE lib/imgui lib/imgui/backends)

# If glfw3 is not found by pkg-config, we try link just glfw
if (GLFW_FOUND)
    target_link_libraries(SolarSystem OpenGL::GL ${GLFW_LIBRARIES})
else()
    target_link_libraries(SolarSystem OpenGL::GL glfw)
endif()
