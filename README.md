<div align="center">

# 🧵 Stitch It Alive!

**Stitch the dashed line. Bring the Kantha alive.**

An interactive Computer Graphics game inspired by Nakshi Kantha embroidery — guide a sewing needle along dashed stitch paths on a woven quilt, complete five patterns, and watch your artwork come alive in animated 3D celebration scenes.

[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![OpenGL 3.3 Core](https://img.shields.io/badge/OpenGL-3.3%20Core-5586A2?style=flat-square&logo=opengl&logoColor=white)](https://www.opengl.org/)
[![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C?style=flat-square&logo=cmake&logoColor=white)](https://cmake.org/)
[![GLFW](https://img.shields.io/badge/GLFW-vendored-2C3E50?style=flat-square)](https://www.glfw.org/)
[![GLM](https://img.shields.io/badge/GLM-vendored-6B4FBB?style=flat-square)](https://glm.g-truc.net/)

</div>

---

## 📑 Contents

- [About the Game](#about-the-game)
- [Features](#features)
- [How to Play](#how-to-play)
- [Championship Scoring](#championship-scoring)
- [Course Topics Covered](#course-topics-covered)
- [Build and Run](#build-and-run)
- [Testing](#testing)
- [Project Structure](#project-structure)
- [Team](#team)

---

## About the Game

**Stitch It Alive!** is a Computer Graphics project inspired by the traditional Nakshi Kantha embroidery of Bengal. You guide a sewing needle along dashed stitch paths on a woven quilt. Every stitch you make follows the woven cloth — finish a pattern, and the artwork comes alive in an animated 3D celebration scene: a blooming flower, a swimming fish, a fluttering butterfly, a beating heart, and a singing bird.

| | |
|---|---|
| **Type** | Interactive Computer Graphics game |
| **Language** | C++17 |
| **Graphics** | OpenGL 3.3 Core |
| **Libraries** | GLFW, GLAD, GLM — all vendored in `external/`, no download needed |
| **Build system** | CMake (Visual Studio 2022) |
| **Game modes** | Practice (5 levels) · Two-player Championship |
| **Tests** | 2 automated CTest suites (undo + championship scoring) |

The project ships in two editions:

- **`MAIN.cpp`** — the complete single-file application, including the camera helper. Use it when one source file is required.
- **`src/`** — the same project organized into small modules, one responsibility per file. This is the edition developed in this repository.

---

## Features

### 🧷 Practice mode

- Five stitch-path designs to complete on the cloth board: **Flower, Fish, Butterfly, Bird, Nakshi Kantha**
- Move the needle with the mouse (keyboard works too) and stitch along the dashed guides
- **Combo scoring** and **golden spools** for accurate stitching
- **Thread breaks** when you stray — and **snapshot-based undo** that restores the exact previous state
- Finishing each design triggers a full 3D celebration scene

### 🏆 Two-player Championship

- Player 1 and Player 2 stitch the **same design** in turns, each from a fresh board
- Same path, same **time limit**, **3 lives** and **3 golden spools** per turn — fair by design
- Score comes from stitches, accuracy, combo, finishing time, and golden spools (full table below)
- The higher score wins the level; only the winner's artwork comes alive
- Equal scores are a draw — nothing comes alive. The champion is decided by total score

### ✨ "Alive" celebrations

- Animated 3D scenes built from lit meshes, animated by time-driven translation, rotation, and scaling matrices — petals bloom, tails swing, wings flap, the heart beats
- The Kantha finale places all five scenes together on stage
- The other player's work stays on screen as flat stitching in the corner

---

## How to Play

**Menu:** **Enter** — Championship · **H** — Help · **Esc** — Exit · **1–5** — single-player practice levels

### Practice mode

| Input | Action |
|---|---|
| Mouse | Move the needle (keys also work: arrows or WASD) |
| U or Backspace | Undo the last stitch |
| R | Restart the level |
| V / 1 2 3 | 2D–3D view / lighting |
| Click, Enter, or Space | Continue after a celebration or result |
| Escape | Menu |

### Championship mode

Two players take turns on the same design. The clock starts with the first movement; a turn ends when the design is finished, time runs out, or all lives are lost.

| Action | Player 1 | Player 2 |
|---|---|---|
| Start turn | Click (or Space) | Click (or Enter) |
| Move needle | Mouse (keys also work: **W A S D**) | Mouse (keys also work: **arrow keys**) |
| Undo stitch | Q | Backspace |

> **Tips**
>
> - The mouse steers the needle for both players, so a whole match can be played with the mouse alone.
> - Both players: **Esc** pause · **V** 2D/3D view · **1 2 3** lighting.
> - **[ ]** on Player 1's ready screen changes the time limit (defaults live in `defaultTimeLimit` in `champion_levels.cpp`).
> - Restart is disabled during championship matches.

---

## Championship Scoring

| Part | Points |
|---|---|
| Stitches and combo | 10 + combo (max 20) for each stitch |
| Accuracy | up to 10 for each stitch |
| Finishing the design | 1,000 |
| Time bonus (finished only) | 10 for each second left |
| Best combo | 5 × combo |
| Golden spool | 250 each |
| Thread break | −250 each |

The higher score wins the level; equal scores are a draw. Only the winner's artwork comes alive (the winner may have an unfinished design). On a draw nothing comes alive. The champion has the higher total score.

---

## Course Topics Covered

| Topic | Where to see it |
|---|---|
| `GL_POINTS`, `GL_LINES`, `GL_LINE_STRIP`, `GL_LINE_LOOP`, `GL_TRIANGLES`, `GL_TRIANGLE_STRIP`, `GL_TRIANGLE_FAN` | `primitives.cpp` (star & confetti in-game), `drawing_2d.cpp` |
| 2D shapes & circles (midpoint algorithm and triangles) | `batch.cpp`, `primitives.cpp` |
| 2D translation, rotation, scaling | `primitives.cpp` (star) |
| 3D meshes — cube, sphere, pyramid, plane, cylinder | `meshes.cpp`, `celebration_*.cpp` |
| 3D transformation matrices | `drawing_3d.cpp`, `celebration_*.cpp` |
| Lighting — ambient, diffuse, specular | `shaders.cpp`, `drawing_3d.cpp` |
| Texture mapping | `textures.cpp`, `drawing_3d.cpp` |
| Camera & perspective projection | `basic_camera.h`, `input.cpp`, `drawing_3d.cpp` |

---

## Build and Run

All libraries (GLFW, GLAD, GLM) live in `external/`, so **no internet or Python is needed to build**.

### Visual Studio 2022

1. Install Visual Studio 2022 with the **Desktop development with C++** workload.
2. Open the project folder with **File → Open → Folder**.
3. Wait for CMake to finish (if it picks up an old cache: **Project → Delete Cache and Reconfigure**).
4. Choose `stitch_it_alive.exe` (modular) or `stitch_it_alive_single.exe` (single file) as the startup item and press **F5**.

### From a Developer PowerShell

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\stitch_it_alive.exe
```

| Target | What it is |
|---|---|
| `stitch_it_alive` | Modular edition built from `src/` |
| `stitch_it_alive_single` | Single-file edition built from `MAIN.cpp` |
| `undo_state_test` / `championship_test` | Automated logic tests (with `-DBUILD_TESTING=ON`) |

> **Note**
>
> `MAIN.cpp` is generated from `src/`. Edit the modules in `src/`, then regenerate it with `python tools/make_single_file.py`. Build output and local downloads are excluded by `.gitignore`; only source files and project configuration belong in the repository.

---

## Testing

Two automated test suites verify the game logic without opening a window:

```powershell
ctest --test-dir build -C Release --output-on-failure
```

| Test | Covers |
|---|---|
| `undo_state_test` | Snapshot-based undo restores the exact previous game state |
| `championship_test` | Turns, fresh boards, scoring formula, winner & totals |

---

## Project Structure

```
Stitch-It-Alive/
├── CMakeLists.txt            # Build configuration (both editions + tests)
├── README.md
├── .gitignore
├── external/                 # Vendored libraries: glad · glfw · glm
├── src/                      # Modular game source (tables below)
├── tests/                    # undo_state_test.cpp · championship_test.cpp
├── MAIN.cpp                  # Generated single-file edition (tools/)
├── tools/                    # make_single_file.py + banner
└── .github/workflows/ci.yml  # Automatic build check on GitHub
```

### 🧵 Sewing gameplay — Member 1 (in this repository)

**Drawing**

| File | Role |
|---|---|
| `src/batch.cpp` | Batched 2D shapes — rect, disc, ellipse, ring, line |
| `src/font.cpp` | Stroke font and text helpers |
| `src/primitives.cpp` | Required GL primitive demos: POINTS, LINES, LINE_LOOP, LINE_STRIP, TRIANGLE_FAN, TRIANGLE_STRIP |
| `src/drawing_2d.cpp` | Cloth board, dashed stitch path, needle and stitches |

**State, input & shared headers**

| File | Role |
|---|---|
| `src/core_types.h` | Constants, palette and shared basic types |
| `src/game_types.h` | Level, texture and screen enums |
| `src/kantha_common.h` | Shared module interfaces and mouse helpers |
| `src/state.cpp` | Shared game state and camera ray |
| `src/input.cpp` | Keyboard + mouse input converted to board coordinates |

**Levels & gameplay**

| File | Role |
|---|---|
| `src/levels.cpp` | The five practice stitch paths |
| `src/level_flow.cpp` | Level start, thread break and undo snapshots |
| `src/gameplay.cpp` | Needle movement, stitch detection, combo and spool scoring |

**Championship**

| File | Role |
|---|---|
| `src/champion_levels.cpp` | Five championship designs and time limits |
| `src/championship.cpp` | Turns, accuracy, scoring and winner |
| `src/championship_ui.cpp` | Turn intro, level result and final result screens |

### 🌌 Rest of the full project — Member 2

| Group | Files | Role |
|---|---|---|
| Entry & frame | `src/main.cpp`, `src/frame.cpp` | Window, main loop and per-screen drawing |
| 3D world | `mesh_types.h`, `basic_camera.h`, `math_utils.cpp`, `meshes.cpp`, `shaders.cpp`, `textures.cpp`, `drawing_3d.cpp` | Meshes, GLSL lighting shaders, procedural textures, lit 3D board with spools, lights and shadow |
| Celebrations | `celebration_nature.cpp`, `celebration_creatures.cpp`, `celebration_screen.cpp`, `kit_corner.cpp` | Flower/heart/bird, fish/butterfly/bee, "ALIVE" screen with confetti, animated menu corner |
| Menus & HUD | `menus.cpp`, `hud.cpp` | Menu and help screens; score, lives, time and hint bar |

> The modular build links both members' modules together. This repository currently contains Member 1's sewing-gameplay modules merged into `main`; Member 2's modules join from their own branch.

---

## Team

| Member | Part |
|---|---|
| **Member 1 — Maharab Hasan** | Sewing gameplay: 2D board, needle, stitches, undo, practice levels, scoring and the two-player championship |
| **Member 2** | 3D world, celebration scenes, menus and HUD |

---

<div align="center">

🧵 *Every stitch brings the Kantha a little more alive.* 🧵

</div>

Member 1 — Maharab Hasan: sewing gameplay (2D board, needle, levels, championship).
