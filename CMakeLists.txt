cmake_minimum_required(VERSION 3.28)

# Some environments default `c++` to clang without a usable libstdc++ link line.
if(NOT DEFINED CACHE{CMAKE_CXX_COMPILER} AND EXISTS "/usr/bin/g++")
  set(CMAKE_CXX_COMPILER "/usr/bin/g++" CACHE FILEPATH "C++ compiler")
endif()

project(NonEuclidean LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

file(GLOB SOURCES CONFIGURE_DEPENDS "src/*.cpp")
file(GLOB HEADERS CONFIGURE_DEPENDS "include/non-euclidean/*.h")

add_executable(non-euclidean ${SOURCES} ${HEADERS})

# TODO: Once we get to the rewriting stage, we will want to change this include
# path to simply "include". That is because we want to enforce namespacing of
# the included files.
target_include_directories(non-euclidean PRIVATE "include/non-euclidean")

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)

target_compile_definitions(non-euclidean PRIVATE GLEW_NO_GLU)

target_link_libraries(non-euclidean PRIVATE
  OpenGL::GL
  GLEW::GLEW
  glfw
)

# Resolve assets/models, assets/shaders, assets/textures relative to the repo root.
set_property(TARGET non-euclidean PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

# Convenience: copy a run script hint into the build tree (optional no-op marker).
file(WRITE "${CMAKE_BINARY_DIR}/WORKING_DIRECTORY.txt"
  "Run non-euclidean with cwd=${CMAKE_SOURCE_DIR}\n")
