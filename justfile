build:
  cmake -B build
  cmake --build build

run: build
  cd {{justfile_directory()}} && ./build/non-euclidean
