# RoboticsLab OpenGL

An interactive 3D robotics laboratory visualization built with OpenGL 4.x and Phong shading. Walk around the lab, read robot specs, and trigger per-robot animations — all rendered in real time.

![Lab Preview](res/poster.png)

---

## Features

- Real-time Phong shading (ambient + diffuse + specular) with multiple point lights
- 5 robot models loaded via **Assimp** (STL & GLTF/GLB)
- First-person camera with wall collision detection
- Proximity-based info panel — approach a robot to see its specs
- Per-robot toggle animation (SPACE key) — each robot animates independently
- Vinyl tile floor texture with tiled UV mapping
- Wall posters with correct aspect-ratio scaling
- Lab door with metal frame and brass handle

---

## Robots

| Robot | Type | Animation |
|---|---|---|
| ROBOTIS OP3 | Humanoid (20 DOF) | Arm wave + head pan |
| TurtleBot3 Burger | Mobile | Full rotation |
| HR-OS1 Endo / Orion | Humanoid | Bob + slow spin |
| THORMANG3 | Humanoid | Dual arm wave + head pan |
| Husky A300 | UGV | Bob + slow spin |

---

## Controls

| Key | Action |
|---|---|
| `W A S D` | Move |
| Mouse | Look around |
| `SPACE` | Toggle nearest robot animation |
| `ESC` | Quit |

---

## Requirements

- OpenGL 4.1+
- CMake ≥ 3.16
- C++17 compiler (GCC / Clang)
- GLFW3, GLM, Assimp, FreeType2

**Arch / CachyOS:**
```bash
sudo pacman -S glfw glm assimp freetype2 cmake gcc
```

**Ubuntu / Debian:**
```bash
sudo apt install libglfw3-dev libglm-dev libassimp-dev libfreetype6-dev cmake build-essential
```

---

## Build & Run

```bash
git clone <repo-url>
cd RoboticsLab-OpenGL
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
./robotics_lab
```

> Run from inside the `build/` directory so relative paths to `../res/` resolve correctly.

---

## Project Structure

```
RoboticsLab-OpenGL/
├── CMakeLists.txt
├── include/          ← headers + vendor (glad, glm, GLFW, stb_image)
├── src/              ← C++ source files
│   └── vendor/       ← glad.c, stb_image.cpp
└── res/
    ├── shaders/      ← phong.vert / phong.frag
    ├── models/       ← STL & GLTF robot models
    └── image/        ← wall posters
```

---

## Course Info

| | |
|---|---|
| Course | Grafika Komputer (Computer Graphics) |
| Semester | 4 — 2025/2026 |
| University | Universitas Negeri Malang |
| Author | Syahrul Zahid |
