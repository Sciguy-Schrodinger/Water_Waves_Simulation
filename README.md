# Water Simulation — OpenGL/C++

A real-time water simulation in OpenGL/C++ featuring animated background waves, expanding ripple rings on click, and a top-down camera. Built as a single-file learning project to explore **vertex-shader wave displacement**, **mouse-to-world mapping**, **per-instance uniform arrays**, and **stateful effects** (a list of expanding rings).

---

## Features

- **Animated background waves** — four superposed directional sine waves (`wave1 + wave2 + wave3 + wave4`), each with its own amplitude, wave number, and angular speed, randomized at startup.
- **Expanding ripple rings on click** — each left-click spawns a ring at the mouse position, which expands outward and fades after its lifetime.
- **Multiple simultaneous rings** — a `vector<Ring>` of active rings, each with its own position, creation time, and lifetime; the rings are drawn in a loop and reaped when their lifetime expires.
- **Top-down camera** — `lookAt((0,5,0), (0,0,0), (0,0,1))` (note the `up = (0,0,1)`, which flips the screen-to-world X mapping).
- **Per-ring uniforms** — the wave vertex shader takes arrays `pos[N]` and `rippleStartTime[N]` (with `N = 10`) and loops over the active ripples, summing their contributions (`superposition`).
- **Water color by height** — the fragment shader mixes deep/shallow water by the vertex's height.

---

## Requirements

- **C++ compiler** (g++, clang++)
- **OpenGL 3.3+** core profile
- **GLEW**
- **GLFW 3**
- **GLM**

### Linux install (Debian/Ubuntu)

bash
sudo apt install g++ libgl1-mesa-dev libglew-dev libglfw3-dev libglm-dev

## Compile

g++ Water_Waves.cpp -lGL -lGLEW -lglfw -o water

## Run

./water

## Controls

Input	| Action

Left click	| Spawn an expanding ripple ring at the mouse position

Window close	| Exit
