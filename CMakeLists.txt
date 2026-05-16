cmake_minimum_required(VERSION 3.10)
project(TUGASAKHIR1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add source files
set(SOURCES
    src/main.cpp
    src/glad.c
)

# Create executable
add_executable(TUGASAKHIR1 ${SOURCES})

# Include directories
target_include_directories(TUGASAKHIR1 PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

# Find and link libraries
find_package(OpenGL REQUIRED)
target_link_libraries(TUGASAKHIR1 PRIVATE OpenGL::GL)

# GLFW library
if(WIN32)
    target_link_directories(TUGASAKHIR1 PRIVATE ${CMAKE_SOURCE_DIR}/lib)
    target_link_libraries(TUGASAKHIR1 PRIVATE glfw3dll glfw3)
else()
    target_link_libraries(TUGASAKHIR1 PRIVATE glfw3)
endif()

# Assimp
find_package(assimp REQUIRED)
target_link_libraries(TUGASAKHIR1 PRIVATE assimp::assimp)

# GLM (header-only)
find_package(glm REQUIRED)
target_link_libraries(TUGASAKHIR1 PRIVATE glm::glm)

# stb_image (header-only, included in project)
target_include_directories(TUGASAKHIR1 PRIVATE ${CMAKE_SOURCE_DIR}/include/stb)

# Set output directory
set_target_properties(TUGASAKHIR1 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)
