/*
 * STITCH IT ALIVE!
 * Shared game state, input snapshots, and camera resources.
 */

#include "kantha_common.h"

GLFWwindow* g_window = nullptr;
Screen g_screen = MENU;
vector<LevelDef> g_levels;
int g_levelIndex = 0;

glm::vec2 g_needlePos(0, 0), g_needleVel(0, 0);
float g_needleDir = PI * 0.5f;             // Needle facing angle in radians.
int g_progress = 1;                        // Number of completed path points.
int g_lives = 3;
float g_offPathTime = 0.0f;                // Time spent away from the path.
float g_graceTimer = 0.0f;                 // Grace period after a level starts or the thread breaks.
float g_flashTimer = 0.0f;                 // Red flash duration after a thread break.
float g_levelTime = 0.0f;
float g_celebrateTime = 0.0f;
float g_tNow = 0.0f;
float g_screenTime = 0.0f;
// Score, combo, and bonus spool state
int g_score = 0;                 // Total score for the current level.
int g_combo = 0;                 // Number of stitches in the current combo.
float g_comboTimer = 0.0f;       // Combo expires when this timer reaches zero.
bool g_spoolsGot[3] = {false, false, false};  // Whether each golden spool has been collected.
float g_spoolMsgTimer = 0.0f;    // Bonus pop-up display timer.
glm::vec2 g_spoolMsgPos(0, 0);
int g_spoolMsgValue = 0;


// Mouse control is activated only by actual cursor movement. Window-space
// cursor positions prevent jumps when a level or the 2D/3D view changes.
vector<glm::vec2> g_threadTrail;
bool g_useMouse = false;
glm::vec2 g_mouseWorld(0, 0);
glm::vec2 g_prevMouseWindow(0, 0);
bool g_mouseReset = true;
vector<int> g_stitchScores;   // Points awarded for each stitch, recorded for exact undo.
vector<StitchSnapshot> g_undoHistory;   // State before each recorded stitch.

// Camera and viewport state for 3D scenes
glm::mat4 g_view(1.0f), g_proj(1.0f);
glm::vec3 g_camPos(0, 1.6f, 7.5f);
int g_fbW = SCR_W, g_fbH = SCR_H;   // Size of the 16:9 drawing area.
int g_vpX = 0, g_vpY = 0;           // Offset of the drawing area inside the window.
int g_rawW = SCR_W, g_rawH = SCR_H; // Full framebuffer dimensions.


// Keyboard edge detection using current and previous key states
vector<char> g_curKeys, g_prevKeys;
vector<int> g_keyEvents; // GLFW press events preserve quick key taps.
bool g_mouseClick = false; // Left mouse button pressed since the last frame.

Championship g_champ;
glm::mat4 g_sceneXform(1.0f);
bool g_sceneDecor = true;

// 3D board camera (V toggles between 2D and 3D)
bool g_board3D = true;
bool g_ambientOn = true, g_diffuseOn = true, g_specularOn = true; // Lighting toggles available during gameplay.
BasicCamera board_camera(0.0f, -6.0f, 8.8f, 0.0f, -0.2f, 0.0f);
