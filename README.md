# Stitch It Alive!

Stitch It Alive! is an interactive Computer Graphics project inspired by Nakshi Kantha embroidery. The player guides a sewing needle along dashed stitch paths on a woven quilt. Completing five patterns activates animated 3D celebration scenes featuring a flower, fish, butterfly, heart, and bird.

The project uses C++17, OpenGL 3.3 Core, GLFW, GLAD, GLM, and CMake. This package includes two source editions:

- `MAIN.cpp` is the complete single-file application, including the camera helper. Use this file when one source file is required.
- `src/` contains the same project organized into smaller modules for readability and maintenance.

## Source Structure

```text
STITCH_IT_ALIVE/
├── MAIN.cpp                   # Complete application in one source file
├── CMakeLists.txt
├── README.md
├── .gitignore
├── .github/
│   └── workflows/
│       └── ci.yml           # GitHub Actions build and test workflow
├── tests/
│   ├── undo_state_test.cpp    # Undo and snapshot tests
│   └── championship_test.cpp  # Turn, scoring, winner, and total tests
├── tools/
│   └── make_single_file.py    # Rebuilds MAIN.cpp from src/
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

## Build and Run (Visual Studio 2022)

All libraries (GLFW, GLAD, GLM) are inside `external/`, so no internet or Python is needed to build.

1. Install Visual Studio 2022 with **Desktop development with C++**.
2. Extract the project, then use **File > Open > Folder** and pick `STITCH_IT_ALIVE`.
3. Wait for CMake to finish (if it used an old cache: **Project > Delete Cache and Reconfigure**).
4. Choose `stitch_it_alive.exe` or `stitch_it_alive_single.exe` as the startup item and press **F5**.

From a Developer PowerShell:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\stitch_it_alive.exe
```

`MAIN.cpp` is generated from `src/`. Edit `src/`, then run `python tools/make_single_file.py`.

## Championship

Menu: **Enter** championship, **H** help, **Esc** exit, **1-5** single-player practice.

Five levels: Flower, Fish, Butterfly, Bird, Nakshi Kantha (Heart is part of the Kantha and stays in practice).
Player 1 stitches, then Player 2 stitches the same design from a fresh board: same path, time limit, 3 lives,
and 3 golden spools. The clock starts with the first movement. A turn ends when the design is finished,
time runs out, or all lives are lost.

| Action | Player 1 | Player 2 |
|---|---|---|
| Start turn | Click (or Space) | Click (or Enter) |
| Move needle | Mouse (keys also work) | Mouse (keys also work) |
| Undo stitch | Q | Backspace |

The mouse steers the needle for both players, so a match can be played with the mouse alone.
Keys still work: Player 1 uses **W A S D** and Player 2 uses the **arrow keys**. Both: **Esc** pause,
**V** 2D/3D, **1 2 3** lighting. **[ ]** on Player 1's ready screen changes the time limit
(defaults are in `defaultTimeLimit` in `champion_levels.cpp`). Restart is disabled in matches.

### Score

| Part | Points |
|---|---|
| Stitches and combo | 10 + combo (max 20) for each stitch |
| Accuracy | up to 10 for each stitch |
| Finishing the design | 1000 |
| Time bonus (finished only) | 10 for each second left |
| Best combo | 5 x combo |
| Golden spool | 250 each |
| Thread break | -250 each |

The higher score wins the level; equal scores are a draw. Only the winner's artwork comes alive (the winner
may have an unfinished design). On a draw nothing comes alive. The champion has the higher total score.

### Winning animation

The winner screen draws an animated 3D scene built from lit meshes: translation, rotation, and scaling
matrices change with time (petals bloom, the tail swings, wings flap, the heart beats). The Kantha finale
places all five scenes together with one extra parent matrix (`g_sceneXform`). The other player's work is
shown as flat stitching in the corner.

## Where the course topics are

| Topic | Source |
|---|---|
| GL_POINTS, LINES, LINE_STRIP, LINE_LOOP, TRIANGLES, TRIANGLE_STRIP, TRIANGLE_FAN | `primitives.cpp` (star and confetti in the game), `drawing_2d.cpp` |
| 2D shapes, circles (midpoint and triangles) | `batch.cpp`, `primitives.cpp` |
| 2D translation, rotation, scaling | `primitives.cpp` (star), `drawing_2d.cpp` |
| 3D cube, sphere, pyramid, plane, cylinder | `meshes.cpp`, `celebration_*.cpp` |
| 3D transformation matrices | `drawing_3d.cpp`, `celebration_*.cpp` |
| Lighting (ambient, diffuse, specular) | `shaders.cpp`, `drawing_3d.cpp` |
| Texture mapping | `textures.cpp`, `drawing_3d.cpp` |
| Camera and perspective projection | `basic_camera.h`, `input.cpp`, `drawing_3d.cpp` |

## Practice Controls

| Input | Action |
|---|---|
| Mouse | Move the needle (keys also work: arrows or WASD) |
| U or Backspace | Undo the last stitch |
| R | Restart the level |
| V / 1 2 3 | 2D-3D view / lighting |
| Click, Enter, or Space | Continue after a celebration or result |
| Escape | Menu |

## GitHub

The extracted folder is ready to be initialized as a Git repository. Build output and local dependency downloads are excluded by `.gitignore`; source files and project configuration are the files to commit.

Member 1 — Maharab Hasan: sewing gameplay (2D board, needle, levels, championship).
- Member 2: 3D world - meshes, shaders, textures, celebrations, menus
