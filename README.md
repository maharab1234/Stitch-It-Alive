<div align="center">

# 🧵 Stitch It Alive!

[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![OpenGL 3.3 Core](https://img.shields.io/badge/OpenGL-3.3%20Core-5586A2?style=flat-square&logo=opengl&logoColor=white)](https://www.opengl.org/)
[![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C?style=flat-square&logo=cmake&logoColor=white)](https://cmake.org/)
[![GLFW](https://img.shields.io/badge/GLFW-vendored-2C3E50?style=flat-square)](https://www.glfw.org/)
[![GLM](https://img.shields.io/badge/GLM-vendored-6B4FBB?style=flat-square)](https://glm.g-truc.net/)

</div>

Stitch It Alive! is an interactive Computer Graphics project inspired by Nakshi Kantha embroidery. The player guides a sewing needle along dashed stitch paths on a woven quilt. Completing five patterns activates animated 3D celebration scenes featuring a flower, fish, butterfly, heart, and bird.

The project uses C++17, OpenGL 3.3 Core, GLFW, GLAD, and GLM with CMake. The source code lives in `src/`, organized into smaller modules by responsibility. A complete single-file edition, `MAIN.cpp`, is also included at the repository root.

| Technology | Purpose |
|---|---|
| 🔵 C++17 | Application language |
| 🟢 OpenGL 3.3 Core | Rendering |
| 🟡 GLFW | Window creation and input |
| ⚪ GLAD | OpenGL function loader |
| 🟣 GLM | Mathematics (vectors, matrices) |
| 🔴 CMake | Build configuration |

## Contents

- ✨ [Features](#features)
- 🎮 [How to Play](#how-to-play)
- 🏆 [Championship Scoring](#championship-scoring)
- 🎓 [Course Topics Covered](#course-topics-covered)
- 🔨 [Build and Run](#build-and-run)
- 🧪 [Testing](#testing)
- 📁 [Repository Files](#repository-files)
- 🗂️ [Project Structure](#project-structure)
- 👥 [Team](#team)

## Features

Practice mode:

- Five stitch-path designs on the cloth board: Flower, Fish, Butterfly, Bird, and Nakshi Kantha.
- Needle movement by mouse or keyboard, following the dashed stitch guides.
- Combo scoring and golden spools for accurate stitching.
- Thread breaks for inaccurate movement, with snapshot-based undo that restores the previous game state.
- A 3D celebration scene when a design is completed.

Championship mode:

- Two players stitch the same design in turns, each from a fresh board.
- Both players receive the same path, time limit, three lives, and three golden spools.
- The timer starts with the first movement. A turn ends when the design is finished, the time runs out, or all lives are lost.
- The higher score wins the level. Equal scores are a draw.
- Only the winner's artwork comes alive. On a draw, nothing comes alive. The champion is decided by total score.

Celebration scenes:

- Animated 3D scenes constructed from lit meshes and animated with time-dependent translation, rotation, and scaling matrices.
- The Nakshi Kantha finale presents all five scenes together.
- The other player's work is displayed as flat stitching in the corner.

## How to Play

Menu controls: **Enter** championship, **H** help, **Esc** exit, **1-5** single-player practice levels.

### Practice mode

| Input | Action |
|---|---|
| Mouse | Move the needle (keys also work: arrows or WASD) |
| U or Backspace | Undo the last stitch |
| R | Restart the level |
| V / 1 2 3 | 2D-3D view / lighting |
| Click, Enter, or Space | Continue after a celebration or result |
| Escape | Menu |

### Championship mode

| Action | Player 1 | Player 2 |
|---|---|---|
| Start turn | Click (or Space) | Click (or Enter) |
| Move needle | Mouse (keys also work: W A S D) | Mouse (keys also work: arrow keys) |
| Undo stitch | Q | Backspace |

The mouse steers the needle for both players, so a match can be played with the mouse alone. Both players use **Esc** for pause, **V** for the 2D/3D view, and **1 2 3** for lighting. The **[ ]** keys on Player 1's ready screen change the time limit; the defaults are defined in `defaultTimeLimit` in `champion_levels.cpp`. Restart is disabled in championship matches.

## Championship Scoring

| Part | Points |
|---|---|
| Stitches and combo | 10 + combo (max 20) for each stitch |
| Accuracy | up to 10 for each stitch |
| Finishing the design | 1000 |
| Time bonus (finished only) | 10 for each second left |
| Best combo | 5 x combo |
| Golden spool | 250 each |
| Thread break | -250 each |

## Course Topics Covered

| Topic | Source |
|---|---|
| GL_POINTS, GL_LINES, GL_LINE_STRIP, GL_LINE_LOOP, GL_TRIANGLES, GL_TRIANGLE_STRIP, GL_TRIANGLE_FAN | `primitives.cpp` (star and confetti in the game), `drawing_2d.cpp` |
| 2D shapes and circles (midpoint algorithm and triangles) | `batch.cpp`, `primitives.cpp` |
| 2D translation, rotation, scaling | `primitives.cpp` (star) |
| 3D meshes: cube, sphere, pyramid, plane, cylinder | `meshes.cpp`, `celebration_nature.cpp`, `celebration_creatures.cpp` |
| 3D transformation matrices | `drawing_3d.cpp`, `celebration_nature.cpp`, `celebration_creatures.cpp`, `celebration_screen.cpp` |
| Lighting (ambient, diffuse, specular) | `shaders.cpp`, `drawing_3d.cpp` |
| Texture mapping | `textures.cpp`, `drawing_3d.cpp` |
| Camera and perspective projection | `basic_camera.h`, `input.cpp`, `drawing_3d.cpp` |

## Build and Run

> [!NOTE]
> All libraries (GLFW, GLAD, GLM) are contained in `external/`. No internet connection or Python installation is required to build the project.

1. Install Visual Studio 2022 with **Desktop development with C++**.
2. Open the project folder using **File > Open > Folder**.
3. Wait for CMake configuration to complete. If an old cache is used, select **Project > Delete Cache and Reconfigure**.
4. Select `stitch_it_alive.exe` as the startup item and press **F5**.

From a Developer PowerShell:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\stitch_it_alive.exe
```

| Target | Description |
|---|---|
| `stitch_it_alive` | Application built from the modules in `src/` |
| `undo_state_test` | Undo snapshot test |
| `championship_test` | Championship scoring test |

The CMake build compiles the modular edition in `src/`; `MAIN.cpp` is kept at the repository root as a standalone single-file copy of the complete project. Build output and local dependency downloads are excluded by `.gitignore`; source files and project configuration are maintained in the repository.

## Testing

The automated tests check the undo and championship logic without opening a window. The GitHub Actions workflow in `.github/workflows/ci.yml` builds the project and runs the same tests on every push and pull request:

```powershell
ctest --test-dir build -C Release --output-on-failure
```

| Test | Description |
|---|---|
| `undo_state_test` | Verifies that undo restores the previous game state from a snapshot |
| `championship_test` | Verifies turns, fresh boards, scoring, winner determination, and totals |

## Repository Files

Every file outside `external/` is listed here, followed by the vendored libraries. The files in `src/` are described by member in [Project Structure](#project-structure), and the test files are described in [Testing](#testing).

| File | Description |
|---|---|
| `README.md` | Project documentation |
| `CMakeLists.txt` | CMake build configuration for the application and the tests |
| `.gitignore` | Ignored build outputs and editor files |
| `MAIN.cpp` | Complete single-file edition of the project |
| `.github/workflows/ci.yml` | GitHub Actions workflow that builds the project and runs the tests |

### Vendored libraries

| Directory | Contents |
|---|---|
| `external/glad/` | OpenGL function loader (generated C source and headers) |
| `external/glfw/` | GLFW windowing and input library |
| `external/glm/` | GLM mathematics library (header-only) |

## Project Structure

```text
STITCH_IT_ALIVE/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── .github/
│   └── workflows/
│       └── ci.yml           # GitHub Actions build and test workflow
├── external/                # Vendored GLAD, GLFW and GLM libraries
├── MAIN.cpp                 # Complete single-file edition
├── tests/
│   ├── undo_state_test.cpp    # Undo and snapshot tests
│   └── championship_test.cpp  # Turn, scoring, winner, and total tests
└── src/
    ├── main.cpp                 # Application initialization and main loop
    ├── kantha_common.h          # Module interfaces and shared declarations
    ├── core_types.h             # Constants, palette, and math declarations
    ├── mesh_types.h             # Mesh, mesh-builder, and shader types
    ├── game_types.h             # Level, texture, batching, and screen types
    ├── basic_camera.h           # Reusable lookAt camera helper
    ├── math_utils.cpp           # Colour and transformation mathematics
    ├── meshes.cpp               # Cube, sphere, pyramid, and plane meshes
    ├── shaders.cpp              # OpenGL shader sources and resources
    ├── textures.cpp             # Procedural cloth and noise textures
    ├── batch.cpp                # Batched 2D drawing
    ├── font.cpp                 # Smooth stroke font and text helpers
    ├── champion_levels.cpp      # Five championship designs and time limits
    ├── championship.cpp         # Turns, scoring, winners (no drawing)
    ├── championship_ui.cpp      # Turn guide, results, winner and champion screens
    ├── levels.cpp               # Five stitch-path level definitions
    ├── state.cpp                # Shared game, input, and camera state
    ├── input.cpp                # Viewport, keyboard, mouse, and camera input
    ├── level_flow.cpp           # Level start, restart, thread break, and undo
    ├── gameplay.cpp             # Needle movement, stitching, and scoring
    ├── drawing_2d.cpp           # Fabric, stitch path, and needle
    ├── hud.cpp                  # Gameplay HUD
    ├── primitives.cpp           # Required OpenGL primitive demonstrations
    ├── drawing_3d.cpp           # Lit 3D board rendering
    ├── celebration_nature.cpp   # Flower and fish celebrations
    ├── celebration_creatures.cpp # Butterfly, heart, and bird celebrations
    ├── kit_corner.cpp           # Animated menu sewing-kit corner
    ├── menus.cpp                # Menu, help, and game-over screens
    ├── celebration_screen.cpp   # Celebration background and result overlay
    └── frame.cpp                # Frame transitions and screen rendering
```

Sewing gameplay modules (Member 1):

| File | Description |
|---|---|
| `src/core_types.h` | Constants, palette and shared basic types |
| `src/game_types.h` | Level, texture and screen enums |
| `src/kantha_common.h` | Shared declarations and mouse helpers |
| `src/batch.cpp` | Batched 2D shape drawing |
| `src/font.cpp` | Stroke font and text helpers |
| `src/primitives.cpp` | GL_POINTS, GL_LINES, GL_LINE_LOOP, GL_LINE_STRIP, GL_TRIANGLE_FAN and GL_TRIANGLE_STRIP demonstrations |
| `src/drawing_2d.cpp` | Cloth board, dashed stitch path, needle and stitches |
| `src/state.cpp` | Shared game state and camera ray |
| `src/input.cpp` | Keyboard and mouse input converted to board coordinates |
| `src/levels.cpp` | Five practice stitch paths |
| `src/level_flow.cpp` | Level start, thread break and undo snapshots |
| `src/gameplay.cpp` | Needle movement, stitch detection, combo and spool scoring |
| `src/champion_levels.cpp` | Five championship designs and time limits |
| `src/championship.cpp` | Turns, accuracy, scoring and winner |
| `src/championship_ui.cpp` | Turn intro, level result and final result screens |

Remaining project modules (Member 2):

| File | Description |
|---|---|
| `src/main.cpp` | Application initialization, main loop and cleanup |
| `src/frame.cpp` | Frame transitions and screen rendering |
| `src/hud.cpp` | Score, lives, time and hint bar |
| `src/menus.cpp` | Menu, help and game-over screens |
| `src/mesh_types.h` | Mesh structure and vertex array helpers |
| `src/basic_camera.h` | Look-at camera class |
| `src/math_utils.cpp` | Colour and transformation mathematics |
| `src/meshes.cpp` | Cube, sphere, pyramid, plane and cylinder meshes |
| `src/shaders.cpp` | GLSL shader sources for ambient, diffuse and specular lighting |
| `src/textures.cpp` | Procedural cloth and noise textures |
| `src/drawing_3d.cpp` | 3D board, spools, lights and shadow |
| `src/celebration_nature.cpp` | Flower and fish celebration scenes |
| `src/celebration_creatures.cpp` | Butterfly, heart and bird celebration scenes |
| `src/celebration_screen.cpp` | Celebration background and result overlay |
| `src/kit_corner.cpp` | Animated 3D sewing-kit corner on the menu |
| `MAIN.cpp` | Complete single-file edition of the project |

Build support files:

| File | Description |
|---|---|
| `.github/workflows/ci.yml` | Automatic build check on GitHub |

## Team

| Member | Responsibility |
|---|---|
| Member 1 — Maharab Hasan Touhid | Sewing gameplay: 2D board, needle, stitches, undo, practice levels, scoring and championship |
| Member 2 — Mirza Jannatul Ferdous | 3D scenes, celebration screens, menus and HUD |

Member 1 — Maharab Hasan Touhid: sewing gameplay (2D board, needle, levels, championship).
- Member 2 — Mirza Jannatul Ferdous: 3D world - meshes, shaders, textures, celebrations, menus

## Git Branch and Pull Request Workflow

This project is maintained with one main branch and two member branches:

| Branch | Responsibility |
|---|---|
| `main` | Stable, reviewed project version. Do not commit directly to this branch. |
| `feature/sewing-gameplay` | Member 1 — sewing gameplay, 2D board, needle, stitches, undo, practice levels, scoring and championship. |
| `feature/3d-world` | Member 2 — 3D world, meshes, shaders, textures, celebration scenes, menus and HUD. |

### Team contribution workflow

1. Start from the latest `main` before beginning a task.
2. Member 1 commits and pushes sewing-gameplay changes to `feature/sewing-gameplay`.
3. Member 2 commits and pushes 3D-world changes to `feature/3d-world`.
4. Each member opens a Pull Request from their own branch into `main`.
5. Review the changed files and run the build/tests before merging.
6. After a Pull Request is merged, both members update their feature branches from the latest `main` before starting the next task.

Coordinate changes to shared headers and shared state between both members to avoid conflicting edits.
