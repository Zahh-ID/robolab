cmake_minimum_required(VERSION 3.10)
project(RoboticsLabOpenGL)

cmake_policy(SET CMP0072 NEW)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
    src/main.cpp
    src/Renderer.cpp
    src/shader.cpp
    src/textures.cpp
    src/Camera.cpp
    src/Window.cpp
    src/Mesh.cpp
    src/SceneObject.cpp
    src/Scene.cpp
    src/InfoPanel.cpp
    src/vendor/stb_image.cpp
    src/vendor/glad.c
)

add_executable(robotics_lab ${SOURCES})

target_include_directories(robotics_lab PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/src/vendor
)
target_compile_options(robotics_lab PRIVATE -O2)

if (WIN32)
    target_compile_definitions(robotics_lab PRIVATE GLFW_STATIC)
    target_link_directories(robotics_lab PRIVATE ${PROJECT_SOURCE_DIR}/lib)
    target_link_libraries(robotics_lab glfw3 opengl32 gdi32)
elseif (UNIX AND NOT APPLE)
    find_package(OpenGL REQUIRED)
    find_package(glfw3 REQUIRED)
    find_package(assimp REQUIRED)
    target_link_libraries(robotics_lab glfw OpenGL::GL dl pthread assimp)
elseif (APPLE)
    find_library(OPENGL_LIBRARY OpenGL)
    find_library(COCOA_LIBRARY Cocoa)
    find_library(IOKIT_LIBRARY IOKit)
    find_library(COREVIDEO_LIBRARY CoreVideo)
    target_link_libraries(robotics_lab ${OPENGL_LIBRARY} ${COCOA_LIBRARY} ${IOKIT_LIBRARY} ${COREVIDEO_LIBRARY})
endif()
