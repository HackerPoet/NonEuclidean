build:
  cmake -S . -B build -DCMAKE_CXX_COMPILER=g++
  cmake --build build

run: build
  cd {{justfile_directory()}} && ./build/non-euclidean
