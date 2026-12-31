#ifndef KANTHA_COMMON_H
#define KANTHA_COMMON_H

// STITCH IT ALIVE! - umbrella header and module interfaces.
// Implementation files include this file; shared data types are separated
// into core_types.h, mesh_types.h, and game_types.h.

#include "core_types.h"
#include "mesh_types.h"
#include "game_types.h"
#include "basic_camera.h"

// GPU resources (shaders.cpp, meshes.cpp, textures.cpp, batch.cpp).
extern Shader g_lit, g_simple;
extern GLuint g_texCloth, g_texNoise;
extern Mesh g_cube, g_sphere, g_pyramid, g_plane, g_cylinder;
extern vector<BVert> g_batch;
extern GLuint g_bVAO, g_bVBO;
extern const char* LIT_VERT;
extern const char* LIT_FRAG;
extern const char* SIMPLE_VERT;
extern const char* SIMPLE_FRAG;

// Shared game, input, and camera state (state.cpp).
extern GLFWwindow* g_window;
extern Screen g_screen;
extern vector<LevelDef> g_levels;
extern int g_levelIndex;
extern glm::vec2 g_needlePos, g_needleVel;
extern float g_needleDir;
extern int g_progress, g_lives;
extern float g_offPathTime, g_graceTimer, g_flashTimer, g_levelTime;
extern float g_celebrateTime, g_tNow, g_screenTime;
extern int g_score, g_combo;
extern float g_comboTimer;
extern bool g_spoolsGot[3];
extern float g_spoolMsgTimer;
extern glm::vec2 g_spoolMsgPos;
extern int g_spoolMsgValue;
extern const glm::vec2 SPOOL_TABLE[5][3];
extern vector<glm::vec2> g_threadTrail;
extern bool g_useMouse;
extern glm::vec2 g_mouseWorld, g_prevMouseWindow;
extern bool g_mouseReset;
extern vector<int> g_stitchScores;
extern vector<StitchSnapshot> g_undoHistory;
extern glm::mat4 g_view, g_proj;
extern glm::vec3 g_camPos;
extern int g_fbW, g_fbH, g_vpX, g_vpY, g_rawW, g_rawH;
extern vector<char> g_curKeys, g_prevKeys;
extern vector<int> g_keyEvents;
extern bool g_mouseClick;   // Left mouse button pressed since the last frame.
extern bool g_board3D;
extern bool g_ambientOn, g_diffuseOn, g_specularOn;
extern BasicCamera board_camera;

// Celebration scenes can be nested inside another scene (the Kantha finale).
extern glm::mat4 g_sceneXform;
extern bool g_sceneDecor;       // Ground, particles, and shadows on/off.

// Mesh factories and procedural textures (meshes.cpp, textures.cpp).
Mesh makeCube();
Mesh makeSphere(float radius, int segments, int rings);
Mesh makePyramid();
Mesh makePlane(float rx, float ry);
Mesh makeCylinder(int segments);
GLuint uploadTexture(const vector<PxF>& px, int size);
GLuint makeClothTexture();
GLuint makeNoiseTexture();

// 2D batching and bitmap text (batch.cpp, font.cpp).
void initBatch();
void bVert(const glm::vec2& p, const glm::vec4& c, const glm::vec2& uv);
void bTri(const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec4& col);
void bQuad(const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const glm::vec4& col);
void bQuadUV(const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d,
             const glm::vec2& ua, const glm::vec2& ub, const glm::vec2& uc, const glm::vec2& ud,
             const glm::vec4& col);
void bRectC(const glm::vec2& center, const glm::vec2& half, const glm::vec4& col);
void bLine(const glm::vec2& a, const glm::vec2& b, float width, const glm::vec4& col);
void bDisc(const glm::vec2& c, float r, const glm::vec4& col, int seg = 22);
glm::vec2 ellipsePt(const glm::vec2& c, float rx, float ry, float rot, float a);
void bEllipse(const glm::vec2& c, float rx, float ry, float rot, const glm::vec4& col, int seg = 26);
void bEllipseRing(const glm::vec2& c, float rx, float ry, float rot, float width,
                  const glm::vec4& col, int seg = 36);
void bRing(const glm::vec2& c, float r, float width, const glm::vec4& col, int seg = 36);
void bRectOutline(const glm::vec2& mn, const glm::vec2& mx, float width, const glm::vec4& col);
glm::mat4 ortho2D();
void flushBatch(const glm::mat4& mvp, bool useTex, GLuint tex, GLenum mode = GL_TRIANGLES);
const char* glyphStrokes(char ch);
float textWidth(const string& s, float scale);
void drawText(const string& s, float x, float yTop, float scale, const glm::vec4& color);
float fitScale(const string& s, float scale, float maxWidth);
void drawTextCentered(const string& s, float cx, float yTop, float scale, const glm::vec4& color);
void drawTextRight(const string& s, float rightX, float yTop, float scale, const glm::vec4& color);

// Levels, input, level flow, and gameplay (levels.cpp, input.cpp, level_flow.cpp, gameplay.cpp).
vector<glm::vec2> quadBezier(glm::vec2 p0, glm::vec2 p1, glm::vec2 p2, int n);
void appendArc(vector<glm::vec2>& pts, glm::vec2 c, float r, float a0, float a1, int n);
glm::vec2 heartPt(float a);
vector<LevelDef> buildLevels();
glm::vec2 spoolPos(int i);
void setViewport();
void updateViewport();
bool keyPressed(int key);
bool keyDown(int key);
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
bool mouseClicked();                 // Left mouse button pressed this frame.
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void clearKeyEvents();
bool in3D();
glm::mat4 boardProj();
glm::mat4 boardMVP();
glm::vec2 mouseWorldPos();
void releaseMouse();
void loadLevel(int index);
void startLevel(int index);
void resetNeedleToStitch();
void breakThread();
void recordUndoSnapshot();
void undoStitch();
void updatePlay(float dt);
void handleDiscreteKeys();

// 2D board, HUD, and graphics primitives (drawing_2d.cpp, hud.cpp, primitives.cpp).
void drawMiniFlower(glm::vec2 c, float s, const glm::vec4& petal, const glm::vec4& center);
void drawFabricBase(bool leftFlower = true);
void drawPathAndNeedle();
void drawHUD();
void midpointCircle(glm::vec2 c, int r, float unit, const glm::vec4& color);
void bresenham(glm::vec2 a, glm::vec2 b, float unit, const glm::vec4& color);
void drawCourseShapes();

// 3D rendering and celebration scenes (drawing_3d.cpp, celebration_*.cpp, kit_corner.cpp).
void drawLit(const Mesh& mesh, const glm::mat4& model, const glm::vec3& tint,
             GLuint tex, float specular = 0.35f);
void drawShape(const Mesh& shape, glm::mat4 parentTrans, glm::vec3 pos, float rotZ, glm::vec3 sc, glm::vec3 color);
void drawBoard3D();
void drawBlobShadow(float x, float z, float sx, float sz);
void drawSceneGround();
void drawAliveKantha(float t);
void drawCelebrationParticles(float t);
void drawAliveFlower(float t);
void drawAliveFish(float t);
void drawAliveButterfly(float t);
void drawAliveHeart(float t);
void drawAliveBird(float t);
void renderKitCorner(float t);

// Screens and frame orchestration (menus.cpp, celebration_screen.cpp, frame.cpp).
void drawMenuDeco();
void drawMenu();
void drawHelp();
void drawGameOver();
void drawCelebrateOverlay();
void renderCelebrate();
void drawFadeOverlay();
void renderFrame();

// Two-player championship (champion_levels.cpp, championship.cpp, championship_ui.cpp).
extern Championship g_champ;
vector<LevelDef> buildChampionshipLevels();
float defaultTimeLimit(int level);
void startChampionship();
void leaveChampionship();
void beginTurn();
void champTrack(float dt);
float champAccuracy();          // 0..1 over the stitches made so far.
void champEndTurn();
void scoreTurn(TurnStats& t, float timeLimit);
int levelWinner();              // 0 or 1, -1 for a draw.
int overallWinner();            // 0 or 1, -1 for a draw.
void afterLevelResult();
void nextLevelOrFinal();
void champKeys();
void drawChampionshipHUD();
void drawTurnIntro();
void drawLevelResult();
void drawFinalResult();
void drawWinnerOverlay();
void drawPanel(float x0, float y0, float x1, float y1, const glm::vec4& border);

// Application cleanup and entry point (main.cpp).
void shutdownApp();

#endif // KANTHA_COMMON_H
