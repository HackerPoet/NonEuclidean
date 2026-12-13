# Non Euclidean Worlds Engine

A cross-platform, non-Euclidean rendering engine written in C++ using OpenGL.
The engine was originally written by CodeParade.
Check out his original video on the renderer at [this link][1].

[1]: https://youtu.be/kEB11PQ9Eo8?si=yxTQEEj4Vbmp17f5

This fork replaces the Win32/WGL host with **GLFW** so the demo builds on Linux (and other platforms with OpenGL + GLFW + GLEW).

## Dependencies

- CMake ≥ 3.28
- A C++17 compiler (g++ recommended)
- OpenGL
- [GLFW](https://www.glfw.org/) 3.x
- [GLEW](http://glew.sourceforge.net/)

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

Or with [just](https://github.com/casey/just):

```bash
just run
```

## Controls

* **Mouse** - Look around
* **WASD** - Movement
* **1 - 7** - Switch between different demo rooms
* **Alt + Enter** - Toggle Fullscreen
* **Esc** - Exit demo
