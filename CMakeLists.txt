cmake_minimum_required(VERSION 3.14)
project(GhostEffect LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG        3.3.8
)
FetchContent_MakeAvailable(glfw)

FetchContent_Declare(
  glad
  GIT_REPOSITORY https://github.com/Dav1dde/glad.git
  GIT_TAG        v0.1.36
)
FetchContent_MakeAvailable(glad)

FetchContent_Declare(
  glm
  GIT_REPOSITORY https://github.com/g-truc/glm.git
  GIT_TAG        0.9.9.8
)
FetchContent_MakeAvailable(glm)

FetchContent_Declare(
  tinygltf
  GIT_REPOSITORY https://github.com/syoyo/tinygltf.git
  GIT_TAG        v2.8.0
)
FetchContent_MakeAvailable(tinygltf)

FetchContent_Declare(
  imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG        v1.89.8
)
FetchContent_MakeAvailable(imgui)

add_executable(GhostEffect
  src/main.cpp
  src/shader.cpp
  src/shader.h
  src/model.cpp
  src/model.h
)

target_include_directories(GhostEffect PRIVATE
  ${glad_SOURCE_DIR}/include
  ${glm_SOURCE_DIR}
  ${tinygltf_SOURCE_DIR}
  ${imgui_SOURCE_DIR}
)

if(NOT TARGET imgui_s)
  file(GLOB IMGUI_CORE
    ${imgui_SOURCE_DIR}/*.cpp
  )
  file(GLOB IMGUI_BACKENDS
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
  )
  add_library(imgui_s STATIC ${IMGUI_CORE} ${IMGUI_BACKENDS})
  target_include_directories(imgui_s PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends ${glfw_SOURCE_DIR}/include)
endif()

target_link_libraries(GhostEffect PRIVATE
  glfw
  glad
  imgui_s
)

# Ensure MSVC compiles source files as UTF-8 so Chinese literals work correctly
if (MSVC)
  target_compile_options(GhostEffect PRIVATE /utf-8)
endif()

if (WIN32)
  target_link_libraries(GhostEffect PRIVATE opengl32)
else()
  find_package(OpenGL REQUIRED)
  target_link_libraries(GhostEffect PRIVATE OpenGL::GL)
endif()

if(EXISTS ${CMAKE_SOURCE_DIR}/assets)
  add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets ${CMAKE_BINARY_DIR}/assets
  )
  add_dependencies(GhostEffect copy_assets)
endif()
