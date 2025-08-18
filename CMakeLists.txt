cmake_minimum_required(VERSION 3.16)
project(BlackHoleRefactored)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm REQUIRED)

# Include directories
include_directories(include)

# Source files
set(SOURCES
    src/main.cpp
    src/Camera.cpp
    src/BlackHole.cpp
    src/Physics.cpp
    src/GridRenderer.cpp
    src/Engine.cpp
)

# Create executable
add_executable(BlackHoleRefactored ${SOURCES})

# Link libraries
target_link_libraries(BlackHoleRefactored
    OpenGL::GL
    glfw
    GLEW::GLEW
    glm::glm
)

# Copy shader files to build directory
file(COPY grid.vert grid.frag DESTINATION ${CMAKE_BINARY_DIR})

# Set compiler flags
if(MSVC)
    target_compile_options(BlackHoleRefactored PRIVATE /W4)
else()
    target_compile_options(BlackHoleRefactored PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Platform-specific settings
if(APPLE)
    target_compile_definitions(BlackHoleRefactored PRIVATE __APPLE__)
endif() 