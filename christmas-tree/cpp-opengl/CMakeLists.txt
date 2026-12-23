cmake_minimum_required(VERSION 3.20)
project(christmas_tree LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED FETCHCONTENT_BASE_DIR OR "${FETCHCONTENT_BASE_DIR}" STREQUAL "")
    if(WIN32)
        file(TO_CMAKE_PATH "$ENV{LOCALAPPDATA}/cpp-deps" DEFAULT_DEPS_DIR)
    else()
        set(DEFAULT_DEPS_DIR "$ENV{HOME}/.cache/cpp-deps")
    endif()
    set(FETCHCONTENT_BASE_DIR "${DEFAULT_DEPS_DIR}" CACHE PATH "Shared external dependency cache" FORCE)
endif()

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW TRUE
)

set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
)

set(GLAD_PROFILE "core" CACHE STRING "" FORCE)
set(GLAD_API "gl=4.1" CACHE STRING "" FORCE)
set(GLAD_GENERATOR "c" CACHE STRING "" FORCE)
set(GLAD_NO_LOADER OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG v0.1.36
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(glfw glm glad)

add_executable(christmas_tree
    src/main.cpp
    src/Application.cpp
    src/Camera.cpp
    src/Renderer.cpp
    src/Scene.cpp
    src/Tree.cpp
    src/Animation.cpp
    src/Mesh.cpp
    src/Shader.cpp
)

target_include_directories(christmas_tree PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(christmas_tree PRIVATE
    glfw
    glad
    glm::glm
)

if(APPLE)
    target_link_libraries(christmas_tree PRIVATE "-framework Cocoa" "-framework IOKit" "-framework CoreVideo")
elseif(UNIX)
    find_package(OpenGL REQUIRED)
    target_link_libraries(christmas_tree PRIVATE OpenGL::GL dl pthread)
endif()

if(MSVC)
    target_compile_options(christmas_tree PRIVATE /W4)
else()
    target_compile_options(christmas_tree PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_custom_command(TARGET christmas_tree POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:christmas_tree>/shaders"
)
