cmake_minimum_required(VERSION 3.20)
project(digital_bouquet LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Store FetchContent dependencies outside the repository so they can be shared across projects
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

add_executable(digital_bouquet
    src/main.cpp
    src/Application.cpp
    src/Camera.cpp
    src/Renderer.cpp
    src/Bouquet.cpp
    src/Flower.cpp
    src/Rose.cpp
    src/Lily.cpp
    src/Leaf.cpp
    src/ParticleSystem.cpp
    src/Animation.cpp
    src/Mesh.cpp
    src/Shader.cpp
)

target_include_directories(digital_bouquet PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(digital_bouquet PRIVATE
    glfw
    glad
    glm::glm
)

if(APPLE)
    target_link_libraries(digital_bouquet PRIVATE "-framework Cocoa" "-framework IOKit" "-framework CoreVideo")
elseif(UNIX)
    find_package(OpenGL REQUIRED)
    target_link_libraries(digital_bouquet PRIVATE OpenGL::GL dl pthread)
endif()

if(MSVC)
    target_compile_options(digital_bouquet PRIVATE /W4)
else()
    target_compile_options(digital_bouquet PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy shaders next to the compiled binary in the external build directory
add_custom_command(TARGET digital_bouquet POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:digital_bouquet>/shaders"
)
