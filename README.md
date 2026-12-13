# Non Euclidean Worlds Engine

A cross-platform, non-Euclidean rendering engine written in C++ using OpenGL.
The engine was originally written by CodeParade.
Check out his original video on the renderer at [this link][1].

[1]: https://youtu.be/kEB11PQ9Eo8?si=yxTQEEj4Vbmp17f5

My reasons for rewriting the engine are twofold.
First, it currently relies heavily on the Windows API, which means it does not run on Linux.
That makes me sad, since I run Linux.
I want to play around with it!
Second, it is a really cool feat technologically, and I figure that rewriting it would help me understand it better.

## Dependencies

- CMake ≥ 3.28
- A C++17 compiler (g++ recommended)
- OpenGL
- GLFW 3.x
- GLEW

On Debian/Ubuntu:

```bash
sudo apt install build-essential cmake libgl1-mesa-dev libglfw3-dev libglew-dev
```

## Build & run

```bash
cmake -S . -B build -DCMAKE_CXX_COMPILER=g++
cmake --build build
# Working directory must be the repo root so assets/ resolves:
./build/non-euclidean
```

Or with just:

```bash
just run
```

## Controls

- Mouse - Look around
- WASD - Movement
- 1 - 7 - Switch between different demo rooms
- Alt + Enter - Toggle Fullscreen
- Esc - Exit demo

