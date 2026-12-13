cmake_minimum_required(VERSION 3.28)

project(NonEuclidean LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

file(GLOB SOURCES CONFIGURE_DEPENDS "src/*.cpp")
file(GLOB HEADERS CONFIGURE_DEPENDS "include/non-euclidean/*.hpp")

add_executable(non-euclidean ${SOURCES} ${HEADERS})

# TODO: Once we get to the rewriting stage, we will want to change this include
# path to simply "include". That is because we want to enforce namespacing of
# the included files.
target_include_directories(non-euclidean PRIVATE "include/non-euclidean")
