// ===========================================================================
// STITCH IT ALIVE!
// C++17 + OpenGL 3.3 Core + GLFW + GLAD + GLM (CMake build; single-file edition)
//
// The player guides a sewing needle along a dashed stitch path on the
// Kantha quilt. Moving too far from the path causes the thread to break.
// Completing a level activates a 3D celebration scene:
// Level 1 flower blooms, Level 2 fish swims, Level 3 butterfly flies,
// Level 4 heart beats, Level 5 bird flies.
// The 2-player championship stitches five further designs in turns.
// This file is generated from src/ by tools/make_single_file.py.
//
// Computer graphics concepts demonstrated:
// Points and lines: path guides and stitches drawn with the Bresenham algorithm
// Circle drawing: midpoint-circle points, target rings, and checkpoints
// Triangles: needle, flower petals, fish tail and fins, and butterfly wings
// Cubes: thread box in the 3D menu corner
// Spheres: yarn ball, flower center, fish body, buttons, and bubbles
// Translation: needle movement, swimming fish, and hovering butterfly
// Rotation: needle orientation, flower rotation, and fish and wing movement
// Scaling: bloom animation, progress bar, and pyramid petals
// Inverse operation: U removes the most recent stitch and subtracts its points
// 2D graphics: gameplay on the fabric, HUD, menus, and text
// 3D graphics: sewing-kit corner and animated celebration scenes
// Modelling: cube, sphere, pyramid, and plane generated in code
// Texture mapping: procedural woven-cloth and noise textures generated in code
//
// Undo restores the stitch/scoring snapshot and returns the needle to the previous path point.
// Controls: Arrow keys, WASD, or mouse move the needle; U or Backspace undoes a stitch;
// R restarts the level (practice), V toggles the 2D/3D view, Esc opens the menu, and Enter advances after a celebration.
// ===========================================================================


// ===== core_types.h ======================================================
// Basic types, constants, palette, and mathematical declarations.

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

using namespace std;

inline const unsigned int SCR_W = 1280, SCR_H = 720;
inline const float PI = 3.14159265f;
inline const float WORLD_W = 12.8f, WORLD_H = 7.2f;

struct Rgb { int r, g, b; };
inline const Rgb PAL_CREAM{250, 240, 214};
inline const Rgb PAL_CRIMSON{146, 43, 51};
inline const Rgb PAL_INDIGO{38, 42, 102};
inline const Rgb PAL_TEAL{10, 110, 115};
inline const Rgb PAL_GOLD{232, 178, 74};
inline const Rgb PAL_LEAF{52, 140, 70};

// Math, colour, and transformation helpers (math_utils.cpp).
float clampf(float v, float lo, float hi);
glm::vec4 col(Rgb c, float a = 1.0f);
glm::vec4 col(int r, int g, int b, float a = 1.0f);
glm::vec4 mixCol(glm::vec4 a, glm::vec4 b, float t);
float smoothstepf(float x);
glm::mat4 Tm(float x, float y, float z);
glm::mat4 Tm3(const glm::vec3& p);
glm::mat4 Rxm(float a);
glm::mat4 Rym(float a);
glm::mat4 Rzm(float a);
glm::mat4 Sm(float x, float y, float z);
glm::mat4 Sm(float s);

// ===== mesh_types.h ======================================================
// Mesh, mesh-building, and shader resource types.

struct Vertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec2 uv;
};

struct Mesh {
    vector<Vertex> verts;
    vector<unsigned int> idx;
    GLuint vao = 0, vbo = 0, ebo = 0;

    Mesh() = default;
    Mesh(vector<Vertex> v, vector<unsigned int> i) : verts(std::move(v)), idx(std::move(i)) {}
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& o) noexcept : verts(std::move(o.verts)), idx(std::move(o.idx)), vao(o.vao), vbo(o.vbo), ebo(o.ebo) { o.vao = o.vbo = o.ebo = 0; }
    Mesh& operator=(Mesh&& o) noexcept {
        if (this != &o) {
            cleanup();
            verts = std::move(o.verts); idx = std::move(o.idx);
            vao = o.vao; vbo = o.vbo; ebo = o.ebo;
            o.vao = o.vbo = o.ebo = 0;
        }
        return *this;
    }
    ~Mesh() { cleanup(); }
    void cleanup() {
        if (ebo) glDeleteBuffers(1, &ebo);
        if (vbo) glDeleteBuffers(1, &vbo);
        if (vao) glDeleteVertexArrays(1, &vao);
        vao = vbo = ebo = 0;
    }
    void upload() {
        if (vao) return;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, pos));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
        glBindVertexArray(0);
    }
    void draw() const {
        if (!vao || idx.empty()) return;
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, (GLsizei)idx.size(), GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }
};

// Flat-shaded triangle builder with automatic winding correction
struct MeshBuilder {
    vector<Vertex> v;
    vector<unsigned int> idx;
    void tri(const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, const glm::vec3& want,
             const glm::vec2& u1, const glm::vec2& u2, const glm::vec2& u3) {
        glm::vec3 a = p1, b = p2, c = p3;
        glm::vec2 ta = u1, tb = u2, tc = u3;
        glm::vec3 n = glm::cross(b - a, c - a);
        if (glm::dot(n, want) < 0.0f) { swap(b, c); swap(tb, tc); n = -n; }
        float l = glm::length(n);
        n = (l > 1e-6f) ? n / l : want;
        unsigned int base = (unsigned int)v.size();
        v.push_back({a, n, ta}); v.push_back({b, n, tb}); v.push_back({c, n, tc});
        idx.push_back(base); idx.push_back(base + 1); idx.push_back(base + 2);
    }
    void quad(const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, const glm::vec3& p4,
              const glm::vec3& want, float uvS = 1.0f) {
        tri(p1, p2, p3, want, {0, 0}, {uvS, 0}, {uvS, uvS});
        tri(p1, p3, p4, want, {0, 0}, {uvS, uvS}, {0, uvS});
    }
};


struct Shader {
    GLuint id = 0;
    Shader() = default;
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& o) noexcept : id(o.id) { o.id = 0; }
    Shader& operator=(Shader&& o) noexcept {
        if (this != &o) { if (id) glDeleteProgram(id); id = o.id; o.id = 0; }
        return *this;
    }
    ~Shader() { if (id) glDeleteProgram(id); }

    bool init(const char* vsSrc, const char* fsSrc, const char* name) {
        auto compile = [](GLuint type, const char* src, const char* what, const char* nm) -> GLuint {
            GLuint s = glCreateShader(type);
            glShaderSource(s, 1, &src, nullptr);
            glCompileShader(s);
            GLint ok = GL_FALSE;
            glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
            if (ok != GL_TRUE) {
                char log[2048];
                glGetShaderInfoLog(s, sizeof(log), nullptr, log);
                printf("[shader] %s %s error:\n%s\n", nm, what, log);
                glDeleteShader(s);
                return 0;
            }
            return s;
        };
        GLuint vs = compile(GL_VERTEX_SHADER, vsSrc, "vertex", name);
        GLuint fs = compile(GL_FRAGMENT_SHADER, fsSrc, "fragment", name);
        if (!vs || !fs) {
            if (vs) glDeleteShader(vs);
            if (fs) glDeleteShader(fs);
            return false;
        }
        id = glCreateProgram();
        glAttachShader(id, vs); glAttachShader(id, fs);
        glLinkProgram(id);
        glDeleteShader(vs); glDeleteShader(fs);
        GLint ok = GL_FALSE;
        glGetProgramiv(id, GL_LINK_STATUS, &ok);
        if (ok != GL_TRUE) {
            char log[2048];
            glGetProgramInfoLog(id, sizeof(log), nullptr, log);
            printf("[shader] %s link error:\n%s\n", name, log);
            glDeleteProgram(id); id = 0;
            return false;
        }
        return true;
    }
    void use() const { if (id) glUseProgram(id); }
    void setMat4(const char* n, const glm::mat4& v) const { glUniformMatrix4fv(glGetUniformLocation(id, n), 1, GL_FALSE, glm::value_ptr(v)); }
    void setVec3(const char* n, const glm::vec3& v) const { glUniform3fv(glGetUniformLocation(id, n), 1, glm::value_ptr(v)); }
    void setFloat(const char* n, float v) const { glUniform1f(glGetUniformLocation(id, n), v); }
    void setInt(const char* n, int v) const { glUniform1i(glGetUniformLocation(id, n), v); }
    void setBool(const char* n, bool v) const { glUniform1i(glGetUniformLocation(id, n), v ? GL_TRUE : GL_FALSE); }
};

// ===== game_types.h ======================================================
// Texture, batching, level, and screen data types.

struct PxF { float r, g, b; };
struct SimpleRNG {
    unsigned int s;
    explicit SimpleRNG(unsigned int seed) : s(seed ? seed : 1) {}
    unsigned int next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float range(float lo, float hi) { return lo + (next() % 10000) / 10000.0f * (hi - lo); }
};


struct BVert { float x, y, r, g, b, a, u, v; };

enum AliveType { ALIVE_FLOWER, ALIVE_FISH, ALIVE_BUTTERFLY, ALIVE_HEART, ALIVE_BIRD, ALIVE_KANTHA };

struct LevelDef {
    string title;
    Rgb thread;
    AliveType alive;
    vector<glm::vec2> path;
    string hint;
    vector<glm::vec2> spools; // Optional; empty means "use SPOOL_TABLE".
};


enum Screen { MENU, HELP, PLAY, CELEBRATE, GAMEOVER, TURN_INTRO, LEVEL_RESULT, FINAL_RESULT };

// Everything measured during one championship turn.
struct TurnStats {
    bool completed = false;
    int progress = 1;           // Path points stitched.
    int total = 2;              // Path points in the design.
    float time = 0.0f;          // Seconds used.
    float accuracy = 0.0f;      // 0..1, time-weighted closeness to the line.
    int breaks = 0;
    int bestCombo = 0;
    int spools = 0;
    int stitchPoints = 0;       // Existing stitch + combo points (without spools).
    int completionBonus = 0, accuracyBonus = 0, timeBonus = 0, comboBonus = 0;
    int spoolBonus = 0, breakPenalty = 0, finalScore = 0;
};

struct Championship {
    bool active = false;
    bool paused = false;
    bool started = false;       // Clock starts with the player's first move.
    int player = 0;             // 0 = Player 1, 1 = Player 2.
    float timeLimit = 60.0f;    // Same for both players of a level.
    float accSum = 0.0f, accTime = 0.0f; // Samples since the last stitch.
    int lastProgress = 1;
    vector<float> stitchAccuracy;        // One value per stitched path point.
    float quitAsked = -10.0f;            // When ESC was first pressed between turns.
    int bestCombo = 0;
    TurnStats turn[2];
    int total[2] = {0, 0};
    int levelsWon[2] = {0, 0};
    vector<glm::ivec2> history; // Final scores of each finished level.
};

// State restored when the most recent stitch is undone.
struct StitchSnapshot {
    int progress = 0;
    int score = 0;
    int combo = 0;
    float comboTimer = 0.0f;
    bool spoolsGot[3] = {false, false, false};
    float spoolMsgTimer = 0.0f;
    glm::vec2 spoolMsgPos = glm::vec2(0.0f);
    int spoolMsgValue = 0;
    vector<int> stitchScores;
};

// ===== basic_camera.h ====================================================
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class BasicCamera {
public:
    glm::vec3 eye, lookAt, V;
    float Zoom;

    BasicCamera(float eyeX, float eyeY, float eyeZ, float lookAtX, float lookAtY, float lookAtZ,
                glm::vec3 viewUpVector = glm::vec3(0.0f, 1.0f, 0.0f))
        : eye(eyeX, eyeY, eyeZ), lookAt(lookAtX, lookAtY, lookAtZ), V(viewUpVector), Zoom(45.0f) {}

    glm::mat4 createViewMatrix() { return glm::lookAt(eye, lookAt, V); }
};

// ===== kantha_common.h ===================================================
// STITCH IT ALIVE! - umbrella header and module interfaces.
// Implementation files include this file; shared data types are separated
// into core_types.h, mesh_types.h, and game_types.h.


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

// ===== math_utils.cpp ====================================================
/*
 * STITCH IT ALIVE!
 * Colour, scalar, and transformation mathematics.
 */


float clampf(float v, float lo, float hi) { return max(lo, min(hi, v)); }

glm::vec4 col(Rgb c, float a) {
    return glm::vec4(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, a);
}
glm::vec4 col(int r, int g, int b, float a) { return col(Rgb{r, g, b}, a); }
glm::vec4 mixCol(glm::vec4 a, glm::vec4 b, float t) {
    return a + (b - a) * clampf(t, 0.0f, 1.0f);
}
float smoothstepf(float x) {
    x = clampf(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

// Matrix helpers for readable translation, rotation, and scaling composition
glm::mat4 Tm(float x, float y, float z) { return glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z)); }
glm::mat4 Tm3(const glm::vec3& p) { return glm::translate(glm::mat4(1.0f), p); }
glm::mat4 Rxm(float a) { return glm::rotate(glm::mat4(1.0f), a, glm::vec3(1, 0, 0)); }
glm::mat4 Rym(float a) { return glm::rotate(glm::mat4(1.0f), a, glm::vec3(0, 1, 0)); }
glm::mat4 Rzm(float a) { return glm::rotate(glm::mat4(1.0f), a, glm::vec3(0, 0, 1)); }
glm::mat4 Sm(float x, float y, float z) { return glm::scale(glm::mat4(1.0f), glm::vec3(x, y, z)); }
glm::mat4 Sm(float s) { return Sm(s, s, s); }

// ===== meshes.cpp ========================================================
/*
 * STITCH IT ALIVE!
 * Procedural cube, sphere, pyramid, and plane mesh generation.
 */


Mesh g_cube, g_sphere, g_pyramid, g_plane, g_cylinder;

Mesh makeCube() {
    MeshBuilder b;
    float h = 0.5f;
    auto V = [](float x, float y, float z) { return glm::vec3(x, y, z); };
    b.quad(V(-h,-h, h), V( h,-h, h), V( h, h, h), V(-h, h, h), glm::vec3(0,0,1));
    b.quad(V( h,-h,-h), V(-h,-h,-h), V(-h, h,-h), V( h, h,-h), glm::vec3(0,0,-1));
    b.quad(V( h,-h, h), V( h,-h,-h), V( h, h,-h), V( h, h, h), glm::vec3(1,0,0));
    b.quad(V(-h,-h,-h), V(-h,-h, h), V(-h, h, h), V(-h, h,-h), glm::vec3(-1,0,0));
    b.quad(V(-h, h, h), V( h, h, h), V( h, h,-h), V(-h, h,-h), glm::vec3(0,1,0));
    b.quad(V(-h,-h,-h), V( h,-h,-h), V( h,-h, h), V(-h,-h, h), glm::vec3(0,-1,0));
    Mesh m(b.v, b.idx); m.upload(); return m;
}

Mesh makeSphere(float radius, int segments, int rings) {
    vector<Vertex> verts;
    vector<unsigned int> idx;
    for (int i = 0; i <= rings; ++i) {
        float theta = PI * i / (float)rings;
        float st = sinf(theta), ct = cosf(theta);
        for (int j = 0; j <= segments; ++j) {
            float phi = 2.0f * PI * j / (float)segments;
            glm::vec3 p(radius * st * cosf(phi), radius * ct, radius * st * sinf(phi));
            glm::vec3 n = (radius > 1e-6f) ? p / radius : glm::vec3(0, 1, 0);
            verts.push_back({p, n, {(float)j / segments, 1.0f - (float)i / rings}});
        }
    }
    int cols = segments + 1;
    for (int i = 0; i < rings; ++i) {
        for (int j = 0; j < segments; ++j) {
            unsigned int a = i * cols + j, b = a + 1, c = a + cols, d = c + 1;
            idx.push_back(a); idx.push_back(b); idx.push_back(d);
            idx.push_back(a); idx.push_back(d); idx.push_back(c);
        }
    }
    Mesh m(verts, idx); m.upload(); return m;
}

Mesh makePyramid() {
    MeshBuilder b;
    glm::vec3 apex(0, 0.5f, 0);
    glm::vec3 c[4] = {{-0.5f,-0.5f,-0.5f}, {0.5f,-0.5f,-0.5f}, {0.5f,-0.5f,0.5f}, {-0.5f,-0.5f,0.5f}};
    for (int i = 0; i < 4; ++i) {
        int j = (i + 1) % 4;
        glm::vec3 mid = (c[i] + c[j]) * 0.5f;
        glm::vec3 want = glm::normalize(glm::vec3(mid.x, 0.45f, mid.z));
        b.tri(c[i], c[j], apex, want, {0, 1}, {1, 1}, {0.5f, 0});
    }
    b.quad(c[0], c[1], c[2], c[3], glm::vec3(0, -1, 0));
    Mesh m(b.v, b.idx); m.upload(); return m;
}

Mesh makePlane(float rx, float ry) {
    vector<Vertex> verts = {
        {{-0.5f,-0.5f,0}, {0,0,1}, {0, 0}},
        {{ 0.5f,-0.5f,0}, {0,0,1}, {rx, 0}},
        {{ 0.5f, 0.5f,0}, {0,0,1}, {rx, ry}},
        {{-0.5f, 0.5f,0}, {0,0,1}, {0, ry}},
    };
    Mesh m(verts, {0, 1, 2, 0, 2, 3}); m.upload(); return m;
}

// Cylinder of radius 0.5 and height 1 along the Z axis (used for thread spools).
Mesh makeCylinder(int segments) {
    MeshBuilder b;
    for (int i = 0; i < segments; ++i) {
        float a0 = 2.0f * PI * i / segments, a1 = 2.0f * PI * (i + 1) / segments;
        glm::vec3 p0(0.5f * cosf(a0), 0.5f * sinf(a0), -0.5f), p1(0.5f * cosf(a1), 0.5f * sinf(a1), -0.5f);
        glm::vec3 up(0, 0, 1), out(cosf((a0 + a1) * 0.5f), sinf((a0 + a1) * 0.5f), 0);
        b.quad(p0, p1, p1 + up, p0 + up, out);
        b.tri({0, 0, 0.5f}, p0 + up, p1 + up, up, {0.5f, 0.5f}, {0, 0}, {1, 0});
        b.tri({0, 0, -0.5f}, p0, p1, -up, {0.5f, 0.5f}, {0, 0}, {1, 0});
    }
    Mesh m(b.v, b.idx); m.upload(); return m;
}

// ===== shaders.cpp =======================================================
/*
 * STITCH IT ALIVE!
 * OpenGL shader source code and shader program resources.
 */


const char* LIT_VERT = R"GLSL(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aUv;
uniform mat4 model, view, proj, normalMatrix;
out vec3 vWorldPos, vNormal;
out vec2 vUv;
void main() {
    vec4 wp = model * vec4(aPos, 1.0);
    vWorldPos = wp.xyz;
    vNormal = mat3(normalMatrix) * aNormal;
    vUv = aUv;
    gl_Position = proj * view * wp;
}
)GLSL";

const char* LIT_FRAG = R"GLSL(
#version 330 core
in vec3 vWorldPos, vNormal;
in vec2 vUv;
uniform sampler2D uTexture;
uniform vec3 uTint, uLightPos, uLightColor, uViewPos;
uniform float uAmbient, uDiffuse, uSpecular, uShininess;
uniform bool uUseTexture;
out vec4 FragColor;
void main() {
    vec3 texel = uUseTexture ? texture(uTexture, vUv).rgb : vec3(1.0);
    vec3 base = uTint * texel;
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightPos - vWorldPos);
    float diff = max(dot(N, L), 0.0);
    vec3 V = normalize(uViewPos - vWorldPos);
    vec3 H = normalize(L + V);
    float spec = pow(max(dot(N, H), 0.0), uShininess);
    float d = length(uLightPos - vWorldPos);
    float att = 1.0 / (1.0 + 0.055 * d + 0.018 * d * d);
    vec3 c = base * uAmbient + (base * diff * uDiffuse + uLightColor * spec * uSpecular) * att * uLightColor;
    // Apply a soft rim light and adjust color saturation.
    float rim = pow(1.0 - max(dot(N, V), 0.0), 3.0) * step(0.1, uSpecular);
    c += vec3(1.0, 0.75, 0.45) * rim * 0.55;
    c = mix(vec3(dot(c, vec3(0.299, 0.587, 0.114))), c, 1.2);
    FragColor = vec4(c, 1.0);
}
)GLSL";

// Flat-color shader with optional texture mapping for 2D drawing
const char* SIMPLE_VERT = R"GLSL(
#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec4 aColor;
layout (location = 2) in vec2 aUv;
uniform mat4 uMVP;
out vec4 vColor;
out vec2 vUv;
void main() {
    vColor = aColor;
    vUv = aUv;
    gl_Position = uMVP * vec4(aPos, 0.0, 1.0);
}
)GLSL";

const char* SIMPLE_FRAG = R"GLSL(
#version 330 core
in vec4 vColor;
in vec2 vUv;
uniform sampler2D uTexture;
uniform bool uUseTexture;
out vec4 FragColor;
void main() {
    vec4 c = vColor;
    if (uUseTexture) c *= texture(uTexture, vUv);
    FragColor = c;
}
)GLSL";

Shader g_lit, g_simple;

// ===== textures.cpp ======================================================
/*
 * STITCH IT ALIVE!
 * Procedural cloth and noise texture generation and upload.
 */


GLuint uploadTexture(const vector<PxF>& px, int size) {
    vector<unsigned char> bytes(px.size() * 3);
    for (size_t i = 0; i < px.size(); ++i) {
        auto cb = [](float v) { return (unsigned char)(clampf(v, 0.0f, 1.0f) * 255.0f); };
        bytes[i * 3 + 0] = cb(px[i].r);
        bytes[i * 3 + 1] = cb(px[i].g);
        bytes[i * 3 + 2] = cb(px[i].b);
    }
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, bytes.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

// Cream woven-cloth texture with a subtle weave pattern and small colored flecks
GLuint makeClothTexture() {
    const int S = 256;
    vector<PxF> px;
    px.reserve(S * S);
    SimpleRNG rng(4242);
    for (int y = 0; y < S; ++y) {
        for (int x = 0; x < S; ++x) {
            float weave = ((x % 2 == 0) ? -0.020f : 0.020f) + ((y % 2 == 0) ? -0.012f : 0.012f);
            float thread = ((x % 4 == 0) ? 0.018f : 0.0f) + ((y % 4 == 0) ? 0.018f : 0.0f); // Woven thread stripes.
            float n = rng.range(-0.025f, 0.025f);
            PxF c{0.93f + weave + thread + n, 0.87f + weave + thread + n, 0.73f + weave + thread + n};
            if ((x % 32 == 15) && (y % 2 == 0)) { c.r -= 0.05f; c.g -= 0.09f; c.b -= 0.04f; } // Faint colored fleck.
            px.push_back(c);
        }
    }
    return uploadTexture(px, S);
}

// Near-white noise texture, tinted for individual objects
GLuint makeNoiseTexture() {
    const int S = 256;
    vector<PxF> px;
    px.reserve(S * S);
    SimpleRNG rng(999);
    for (int i = 0; i < S * S; ++i) {
        float v = rng.range(0.84f, 1.0f);
        px.push_back({v, v, v});
    }
    return uploadTexture(px, S);
}

GLuint g_texCloth = 0, g_texNoise = 0;

// ===== batch.cpp =========================================================
/*
 * STITCH IT ALIVE!
 * Batched two-dimensional vertices and OpenGL drawing submission.
 */


vector<BVert> g_batch;
GLuint g_bVAO = 0, g_bVBO = 0;

void initBatch() {
    glGenVertexArrays(1, &g_bVAO);
    glGenBuffers(1, &g_bVBO);
    glBindVertexArray(g_bVAO);
    glBindBuffer(GL_ARRAY_BUFFER, g_bVBO);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(BVert), (void*)offsetof(BVert, x));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(BVert), (void*)offsetof(BVert, r));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(BVert), (void*)offsetof(BVert, u));
    glBindVertexArray(0);
}

void bVert(const glm::vec2& p, const glm::vec4& c, const glm::vec2& uv) {
    g_batch.push_back({p.x, p.y, c.r, c.g, c.b, c.a, uv.x, uv.y});
}
void bTri(const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec4& col) {
    bVert(a, col, {0, 0}); bVert(b, col, {0, 0}); bVert(c, col, {0, 0});
}
void bQuad(const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const glm::vec4& col) {
    bTri(a, b, c, col); bTri(a, c, d, col);
}
void bQuadUV(const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d,
                    const glm::vec2& ua, const glm::vec2& ub, const glm::vec2& uc, const glm::vec2& ud,
                    const glm::vec4& col) {
    bVert(a, col, ua); bVert(b, col, ub); bVert(c, col, uc);
    bVert(a, col, ua); bVert(c, col, uc); bVert(d, col, ud);
}
// Draw a rectangle from its center and half extents
void bRectC(const glm::vec2& center, const glm::vec2& half, const glm::vec4& col) {
    bQuad({center.x - half.x, center.y - half.y}, {center.x + half.x, center.y - half.y},
          {center.x + half.x, center.y + half.y}, {center.x - half.x, center.y + half.y}, col);
}
// Draw a thick line segment as a quad
void bLine(const glm::vec2& a, const glm::vec2& b, float width, const glm::vec4& col) {
    glm::vec2 d = b - a;
    float l = glm::length(d);
    if (l < 1e-6f) return;
    glm::vec2 perp(-d.y / l, d.x / l);
    glm::vec2 o = perp * (width * 0.5f);
    bQuad(a - o, a + o, b + o, b - o, col);
}
void bDisc(const glm::vec2& c, float r, const glm::vec4& col, int seg) {
    for (int i = 0; i < seg; ++i) {
        float a0 = 2.0f * PI * i / seg, a1 = 2.0f * PI * (i + 1) / seg;
        bTri(c, c + glm::vec2(cosf(a0) * r, sinf(a0) * r), c + glm::vec2(cosf(a1) * r, sinf(a1) * r), col);
    }
}
glm::vec2 ellipsePt(const glm::vec2& c, float rx, float ry, float rot, float a) {
    glm::vec2 e(cosf(a) * rx, sinf(a) * ry);
    float cr = cosf(rot), sr = sinf(rot);
    return c + glm::vec2(e.x * cr - e.y * sr, e.x * sr + e.y * cr);
}
void bEllipse(const glm::vec2& c, float rx, float ry, float rot, const glm::vec4& col, int seg) {
    for (int i = 0; i < seg; ++i) {
        float a0 = 2.0f * PI * i / seg, a1 = 2.0f * PI * (i + 1) / seg;
        bTri(c, ellipsePt(c, rx, ry, rot, a0), ellipsePt(c, rx, ry, rot, a1), col);
    }
}
void bEllipseRing(const glm::vec2& c, float rx, float ry, float rot, float width,
                         const glm::vec4& col, int seg) {
    float irx = max(0.01f, rx - width), iry = max(0.01f, ry - width);
    for (int i = 0; i < seg; ++i) {
        float a0 = 2.0f * PI * i / seg, a1 = 2.0f * PI * (i + 1) / seg;
        glm::vec2 o0 = ellipsePt(c, rx, ry, rot, a0), o1 = ellipsePt(c, rx, ry, rot, a1);
        glm::vec2 i0 = ellipsePt(c, irx, iry, rot, a0), i1 = ellipsePt(c, irx, iry, rot, a1);
        bQuad(o0, o1, i1, i0, col);
    }
}
void bRing(const glm::vec2& c, float r, float width, const glm::vec4& col, int seg) {
    bEllipseRing(c, r, r, 0.0f, width, col, seg);
}
void bRectOutline(const glm::vec2& mn, const glm::vec2& mx, float width, const glm::vec4& col) {
    bLine({mn.x, mn.y}, {mx.x, mn.y}, width, col);
    bLine({mx.x, mn.y}, {mx.x, mx.y}, width, col);
    bLine({mx.x, mx.y}, {mn.x, mx.y}, width, col);
    bLine({mn.x, mx.y}, {mn.x, mn.y}, width, col);
}

glm::mat4 ortho2D() {
    return glm::ortho(-WORLD_W * 0.5f, WORLD_W * 0.5f, -WORLD_H * 0.5f, WORLD_H * 0.5f, -1.0f, 1.0f);
}

void flushBatch(const glm::mat4& mvp, bool useTex, GLuint tex, GLenum mode) {
    if (g_batch.empty()) return;
    g_simple.use();
    g_simple.setMat4("uMVP", mvp);
    g_simple.setBool("uUseTexture", useTex);
    if (useTex) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        g_simple.setInt("uTexture", 0);
    }
    glBindVertexArray(g_bVAO);
    glBindBuffer(GL_ARRAY_BUFFER, g_bVBO);
    glBufferData(GL_ARRAY_BUFFER, g_batch.size() * sizeof(BVert), g_batch.data(), GL_STREAM_DRAW);
    glDrawArrays(mode, 0, (GLsizei)g_batch.size());
    glBindVertexArray(0);
    g_batch.clear();
}

// ===== font.cpp ==========================================================
/*
 * STITCH IT ALIVE!
 * Stroke font glyphs and text drawing helpers.
 */


// Smooth stroke font. Each glyph lives on a 4 x 6 grid; a stroke is a list of
// "xy" points and '|' starts a new stroke. It stays sharp at every window size.
const char* glyphStrokes(char ch) {
    switch (std::toupper(static_cast<unsigned char>(ch))) {
        case 'A': return "00 04 26 44 40|02 42";
        case 'B': return "00 06 36 45 44 33 03|33 42 41 30 00";
        case 'C': return "45 36 16 05 01 10 30 41";
        case 'D': return "00 06 26 44 42 20 00";
        case 'E': return "46 06 00 40|03 33";
        case 'F': return "46 06 00|03 33";
        case 'G': return "45 36 16 05 01 10 30 41 43 23";
        case 'H': return "00 06|40 46|03 43";
        case 'I': return "16 36|26 20|10 30";
        case 'J': return "46 41 30 10 01";
        case 'K': return "00 06|46 02|13 40";
        case 'L': return "06 00 40";
        case 'M': return "00 06 23 46 40";
        case 'N': return "00 06 40 46";
        case 'O': return "16 36 45 41 30 10 01 05 16";
        case 'P': return "00 06 36 45 44 33 03";
        case 'Q': return "16 36 45 41 30 10 01 05 16|22 40";
        case 'R': return "00 06 36 45 44 33 03|23 40";
        case 'S': return "45 36 16 05 04 13 33 42 41 30 10 01";
        case 'T': return "06 46|26 20";
        case 'U': return "06 01 10 30 41 46";
        case 'V': return "06 20 46";
        case 'W': return "06 10 23 30 46";
        case 'X': return "00 46|06 40";
        case 'Y': return "06 23 46|23 20";
        case 'Z': return "06 46 00 40";
        case '0': return "16 36 45 41 30 10 01 05 16|11 35";
        case '1': return "14 26 20|10 30";
        case '2': return "05 16 36 45 44 00 40";
        case '3': return "05 16 36 45 44 33 13|33 42 41 30 10 01";
        case '4': return "30 36 02 42";
        case '5': return "46 06 04 34 43 41 30 10 01";
        case '6': return "36 16 05 01 10 30 41 42 33 03";
        case '7': return "06 46 10";
        case '8': return "13 04 05 16 36 45 44 33 13 02 01 10 30 41 42 33";
        case '9': return "43 13 04 05 16 36 45 41 30 10";
        case '.': return "20 20";
        case ',': return "21 10";
        case ':': return "22 22|24 24";
        case '-': return "13 33";
        case '+': return "13 33|22 24";
        case '/': return "00 46";
        case '%': return "00 46|15 15|31 31";
        case '(': return "36 24 22 30";
        case ')': return "16 24 22 10";
        case '=': return "12 32|14 34";
        case '<': return "35 13 31";
        case '>': return "15 33 11";
        case '!': return "26 22|20 20";
        case '?': return "05 16 36 45 44 23 22|20 20";
        case '_': return "00 40";
        case '\'': return "26 24";
        case '*': return "13 33|22 24|12 34|14 32";
        case '[': return "36 16 10 30";
        case ']': return "16 36 30 10";
        case '|': return "26 20";
        case '&': return "40 04 05 16 26 35 34 01 10 20 42";
        default: return "";
    }
}

float textWidth(const string& s, float scale) {
    if (s.empty()) return 0.0f;
    return (float)s.size() * 5.0f * scale - scale;
}

// Draw text into the current batch. (x, yTop) is the top-left corner in world units.
void drawText(const string& s, float x, float yTop, float scale, const glm::vec4& color) {
    const float width = scale * 0.72f, half = width * 0.5f;
    const float unitX = (scale * 3.8f - width) / 4.0f, unitY = (scale * 5.0f - width) / 6.0f;
    for (size_t i = 0; i < s.size(); ++i) {
        float gx = x + (float)i * 5.0f * scale + half;
        float gy = yTop - 5.0f * scale + half;
        glm::vec2 prev(0.0f);
        bool down = false;
        for (const char* p = glyphStrokes(s[i]); *p;) {
            if (*p == '|') { down = false; ++p; continue; }
            if (*p == ' ') { ++p; continue; }
            glm::vec2 pt(gx + (p[0] - '0') * unitX, gy + (p[1] - '0') * unitY);
            p += 2;
            bDisc(pt, half, color, 8); // Round caps and joints.
            if (down) bLine(prev, pt, width, color);
            prev = pt;
            down = true;
        }
    }
}
// Reduce text scale when necessary to keep it within a panel
float fitScale(const string& s, float scale, float maxWidth) {
    float w = textWidth(s, scale);
    return (w > maxWidth) ? scale * maxWidth / w : scale;
}
void drawTextCentered(const string& s, float cx, float yTop, float scale, const glm::vec4& color) {
    drawText(s, cx - textWidth(s, scale) * 0.5f, yTop, scale, color);
}
void drawTextRight(const string& s, float rightX, float yTop, float scale, const glm::vec4& color) {
    drawText(s, rightX - textWidth(s, scale), yTop, scale, color);
}

// ===== levels.cpp ========================================================
/*
 * STITCH IT ALIVE!
 * Stitch-path construction and the five level definitions.
 */


vector<glm::vec2> quadBezier(glm::vec2 p0, glm::vec2 p1, glm::vec2 p2, int n) {
    vector<glm::vec2> pts;
    for (int i = 0; i <= n; ++i) {
        float t = i / (float)n, u = 1.0f - t;
        pts.push_back(u * u * p0 + 2.0f * u * t * p1 + t * t * p2);
    }
    return pts;
}
void appendArc(vector<glm::vec2>& pts, glm::vec2 c, float r, float a0, float a1, int n) {
    for (int i = 1; i <= n; ++i) {
        float a = a0 + (a1 - a0) * i / (float)n;
        pts.push_back(c + glm::vec2(cosf(a) * r, sinf(a) * r));
    }
}

// Heart curve used by level 4 and its 3D celebration scene
glm::vec2 heartPt(float a) {
    return {16.0f * powf(sinf(a), 3.0f),
            13.0f * cosf(a) - 5.0f * cosf(2 * a) - 2.0f * cosf(3 * a) - cosf(4 * a)};
}

vector<LevelDef> buildLevels() {
    vector<LevelDef> levels;

    {   // Level 1: stem curve up, then circle around the flower head
        LevelDef L;
        L.title = "FLOWER";
        L.thread = {198, 45, 40};
        L.alive = ALIVE_FLOWER;
        L.hint = "Follow the stem, then stitch around the flower head.";
        L.path = quadBezier({-3.4f, -2.7f}, {-2.7f, -1.45f}, {-0.4f, -0.15f}, 20);
        appendArc(L.path, {-0.4f, 0.85f}, 1.0f, -PI * 0.5f, -PI * 0.5f + 2.0f * PI, 48);
        levels.push_back(L);
    }
    {   // Level 2: fish outline as a round ellipse
        LevelDef L;
        L.title = "FISH";
        L.thread = {0, 145, 135};
        L.alive = ALIVE_FISH;
        L.hint = "Stitch the fish outline along the curved path.";
        for (int i = 0; i < 72; ++i) {
            float a = 2.0f * PI * i / 72.0f;
            L.path.push_back({3.3f * cosf(a), 1.45f * sinf(a)});
        }
        L.path.push_back(L.path.front()); // Close the outline without a gap.
        levels.push_back(L);
    }
    {   // Level 3: butterfly wings (figure-eight curve)
        LevelDef L;
        L.title = "BUTTERFLY";
        L.thread = {168, 54, 158};
        L.alive = ALIVE_BUTTERFLY;
        L.hint = "Stitch the figure-eight path around the butterfly wings.";
        for (int i = 0; i < 96; ++i) {
            float a = 2.0f * PI * i / 96.0f;
            L.path.push_back({3.3f * cosf(a), 3.6f * sinf(a) * cosf(a)});
        }
        L.path.push_back(L.path.front()); // Close the outline without a gap.
        levels.push_back(L);
    }
    {   // Level 4: heart
        LevelDef L;
        L.title = "HEART";
        L.thread = {214, 40, 90};
        L.alive = ALIVE_HEART;
        L.hint = "Stitch the heart curve, including the pointed corners.";
        for (int i = 0; i <= 90; ++i)
            L.path.push_back(heartPt(2.0f * PI * i / 90.0f) * 0.17f + glm::vec2(0.0f, 0.2f));
        levels.push_back(L);
    }
    {   // Level 5: bird outline (corner points joined by short straight steps)
        LevelDef L;
        L.title = "BIRD";
        L.thread = {30, 100, 200};
        L.alive = ALIVE_BIRD;
        L.hint = "Stitch from the tail, around the head, and back to the start.";
        const glm::vec2 c[] = {{-4.0f, 0.9f}, {-2.2f, 0.2f}, {-0.8f, 0.7f}, {0.6f, 0.6f}, {1.2f, 1.6f},
                               {2.2f, 1.9f}, {2.9f, 1.4f}, {3.9f, 1.1f}, {2.9f, 0.7f}, {2.6f, -0.5f},
                               {1.4f, -1.6f}, {-0.4f, -1.8f}, {-1.8f, -1.0f}, {-3.9f, -0.6f}, {-4.0f, 0.9f}};
        L.path.push_back(c[0]);
        for (int i = 0; i < 14; ++i) {
            int n = (int)(glm::length(c[i + 1] - c[i]) / 0.2f) + 1;
            for (int k = 1; k <= n; ++k) L.path.push_back(glm::mix(c[i], c[i + 1], k / (float)n));
        }
        levels.push_back(L);
    }
    return levels;
}



extern const glm::vec2 SPOOL_TABLE[5][3] = {
    {{-2.65f, -1.05f}, {1.15f, 0.85f}, {-0.4f, 2.42f}},   // flower
    {{0.0f, 2.05f},   {3.9f, 0.0f},     {-2.15f, -1.70f}}, // fish
    {{2.35f, 2.45f},  {-2.35f, 2.45f},  {2.35f, -2.45f}},  // butterfly
    {{-3.35f, 0.88f},  {3.35f, 0.88f},   {-2.0f, -1.45f}},  // heart
    {{2.2f, 2.55f},   {-0.1f, 1.3f},    {0.4f, -2.4f}},    // bird
};

glm::vec2 spoolPos(int i) {
    int k = max(0, min(i, 2));
    if (g_levelIndex < (int)g_levels.size() && g_levels[(size_t)g_levelIndex].spools.size() == 3)
        return g_levels[(size_t)g_levelIndex].spools[(size_t)k];
    return SPOOL_TABLE[max(0, min(g_levelIndex, 4))][k];
}

// ===== state.cpp =========================================================
/*
 * STITCH IT ALIVE!
 * Shared game state, input snapshots, and camera resources.
 */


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

// ===== input.cpp =========================================================
/*
 * STITCH IT ALIVE!
 * Viewport, keyboard, mouse, and board-camera input handling.
 */


void setViewport() { glViewport(g_vpX, g_vpY, g_fbW, g_fbH); }

void updateViewport() {
    glfwGetFramebufferSize(g_window, &g_rawW, &g_rawH);
    if (g_rawW <= 0 || g_rawH <= 0) { g_rawW = SCR_W; g_rawH = SCR_H; }
    g_fbW = g_rawW;
    g_fbH = g_rawW * 9 / 16;
    if (g_fbH > g_rawH) { g_fbH = g_rawH; g_fbW = g_rawH * 16 / 9; }
    g_fbW = max(1, g_fbW);
    g_fbH = max(1, g_fbH);
    g_vpX = (g_rawW - g_fbW) / 2;
    g_vpY = (g_rawH - g_fbH) / 2;
}

bool keyPressed(int key) {
    if (key < 0 || key > GLFW_KEY_LAST) return false;
    if (find(g_keyEvents.begin(), g_keyEvents.end(), key) != g_keyEvents.end()) return true;
    size_t k = (size_t)key;
    return g_curKeys[k] && !g_prevKeys[k];
}

bool keyDown(int key) {
    if (key < 0 || key > GLFW_KEY_LAST) return false;
    return g_curKeys[(size_t)key] != 0;
}

void keyCallback(GLFWwindow*, int key, int, int action, int) {
    if (action == GLFW_PRESS && key >= 0 && key <= GLFW_KEY_LAST)
        g_keyEvents.push_back(key);
}

bool mouseClicked() { return g_mouseClick; }

void mouseButtonCallback(GLFWwindow*, int button, int action, int) {
    if (action == GLFW_PRESS && button == GLFW_MOUSE_BUTTON_LEFT) g_mouseClick = true;
}

void clearKeyEvents() { g_keyEvents.clear(); g_mouseClick = false; }

bool in3D() { return g_board3D && g_screen == PLAY; }

glm::mat4 boardProj() { return glm::perspective(glm::radians(board_camera.Zoom), WORLD_W / WORLD_H, 0.1f, 100.0f); }

glm::mat4 boardMVP() { return in3D() ? boardProj() * board_camera.createViewMatrix() : ortho2D(); }

glm::vec2 mouseWorldPos() {
    double mx = 0, my = 0;
    glfwGetCursorPos(g_window, &mx, &my);
    int ww = 1, wh = 1;
    glfwGetWindowSize(g_window, &ww, &wh);
    float px = (float)mx * g_rawW / (float)max(1, ww);
    float py = (float)my * g_rawH / (float)max(1, wh);
    float fx = (px - g_vpX) / (float)g_fbW;
    float fy = (py - (g_rawH - g_vpY - g_fbH)) / (float)g_fbH;
    // Keep the cursor inside the 16:9 drawing area, including letterbox bars.
    fx = clampf(fx, 0.0f, 1.0f);
    fy = clampf(fy, 0.0f, 1.0f);
    if (in3D()) { // Cast a ray from the camera through the cursor to the cloth plane.
        glm::mat4 inv = glm::inverse(boardMVP());
        glm::vec4 a = inv * glm::vec4(2 * fx - 1, 1 - 2 * fy, -1, 1), b = inv * glm::vec4(2 * fx - 1, 1 - 2 * fy, 1, 1);
        glm::vec3 n = glm::vec3(a) / a.w, f = glm::vec3(b) / b.w;
        float denom = n.z - f.z;
        if (fabsf(denom) > 1e-5f)
            return glm::vec2(n + (f - n) * (n.z / denom));
        return g_needlePos; // Fallback for a ray parallel to the cloth.
    }
    return glm::vec2(fx * WORLD_W - WORLD_W * 0.5f, (1.0f - fy) * WORLD_H - WORLD_H * 0.5f);
}

void releaseMouse() {
    g_useMouse = false;
    g_mouseReset = true;   // Ignore the resting cursor until it moves again.
}

// ===== level_flow.cpp ====================================================
/*
 * STITCH IT ALIVE!
 * Level initialization, restart, thread break, and undo operations.
 */


void loadLevel(int index) {
    if (g_levels.empty()) return;
    g_levelIndex = max(0, min(index, (int)g_levels.size() - 1));
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    g_needlePos = L.path[0];
    g_needleVel = glm::vec2(0.0f);
    g_needleDir = PI * 0.5f;
    g_progress = 1;
    g_lives = 3;
    g_offPathTime = 0.0f;
    g_graceTimer = 1.5f;
    g_flashTimer = 0.0f;
    g_levelTime = 0.0f;
    g_score = 0;
    g_combo = 0;
    g_comboTimer = 0.0f;
    g_spoolsGot[0] = g_spoolsGot[1] = g_spoolsGot[2] = false;
    g_spoolMsgTimer = 0.0f;
    g_spoolMsgPos = glm::vec2(0.0f);
    g_spoolMsgValue = 0;
    g_threadTrail.clear();
    g_stitchScores.clear();
    g_undoHistory.clear();
    releaseMouse();
}

void startLevel(int index) {
    loadLevel(index);
    g_screen = PLAY;
}

void resetNeedleToStitch() {
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    g_needlePos = L.path[(size_t)max(0, g_progress - 1)];
    g_needleVel = glm::vec2(0.0f);
    g_threadTrail.clear();
    releaseMouse();
}

void breakThread() {
    // Thread break: remove one life and return the needle to the last valid stitch.
    g_lives -= 1;
    g_flashTimer = 0.6f;
    g_offPathTime = 0.0f;
    g_graceTimer = 1.2f;
    resetNeedleToStitch();
    if (g_lives <= 0) {
        if (g_champ.active) champEndTurn();
        else g_screen = GAMEOVER;
    }
}

void recordUndoSnapshot() {
    StitchSnapshot snapshot;
    snapshot.progress = g_progress;
    snapshot.score = g_score;
    snapshot.combo = g_combo;
    snapshot.comboTimer = g_comboTimer;
    for (int i = 0; i < 3; ++i) snapshot.spoolsGot[i] = g_spoolsGot[i];
    snapshot.spoolMsgTimer = g_spoolMsgTimer;
    snapshot.spoolMsgPos = g_spoolMsgPos;
    snapshot.spoolMsgValue = g_spoolMsgValue;
    snapshot.stitchScores = g_stitchScores;
    g_undoHistory.push_back(snapshot);
}

void undoStitch() {
    if (g_progress <= 1 || g_undoHistory.empty()) return;
    const StitchSnapshot snapshot = g_undoHistory.back();
    g_undoHistory.pop_back();
    g_progress = snapshot.progress;
    g_score = snapshot.score;
    g_combo = snapshot.combo;
    g_comboTimer = snapshot.comboTimer;
    for (int i = 0; i < 3; ++i) g_spoolsGot[i] = snapshot.spoolsGot[i];
    g_spoolMsgTimer = snapshot.spoolMsgTimer;
    g_spoolMsgPos = snapshot.spoolMsgPos;
    g_spoolMsgValue = snapshot.spoolMsgValue;
    g_stitchScores = snapshot.stitchScores;
    resetNeedleToStitch();
    g_offPathTime = 0.0f;
    g_graceTimer = 0.8f;
}

// ===== gameplay.cpp ======================================================
/*
 * STITCH IT ALIVE!
 * Needle movement, stitching progress, scoring, and screen input rules.
 */


void updatePlay(float dt) {
    if (g_champ.active && g_champ.paused) return;
    if (keyPressed(GLFW_KEY_V)) {
        g_board3D = !g_board3D;
        releaseMouse();    // The projection changed; ignore the previous cursor position.
    }
    if (keyPressed(GLFW_KEY_1)) g_ambientOn = !g_ambientOn;
    if (keyPressed(GLFW_KEY_2)) g_diffuseOn = !g_diffuseOn;
    if (keyPressed(GLFW_KEY_3)) g_specularOn = !g_specularOn;
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    const vector<glm::vec2>& path = L.path;
    int total = (int)path.size();

    g_levelTime += dt;
    // Combo and bonus pop-up timers
    if (g_comboTimer > 0.0f) { g_comboTimer -= dt; if (g_comboTimer <= 0.0f) g_combo = 0; }
    if (g_spoolMsgTimer > 0.0f) g_spoolMsgTimer -= dt;
    if (g_flashTimer > 0) g_flashTimer -= dt;
    if (g_graceTimer > 0) g_graceTimer -= dt;

    // Input direction
    glm::vec2 wish(0.0f);
    bool keyMove = false;
    // In a championship each player only has their own keys.
    bool useArrows = !g_champ.active || g_champ.player == 1;
    bool useWasd = !g_champ.active || g_champ.player == 0;
    if ((useArrows && keyDown(GLFW_KEY_LEFT)) || (useWasd && keyDown(GLFW_KEY_A))) { wish.x -= 1.0f; keyMove = true; }
    if ((useArrows && keyDown(GLFW_KEY_RIGHT)) || (useWasd && keyDown(GLFW_KEY_D))) { wish.x += 1.0f; keyMove = true; }
    if ((useArrows && keyDown(GLFW_KEY_UP)) || (useWasd && keyDown(GLFW_KEY_W))) { wish.y += 1.0f; keyMove = true; }
    if ((useArrows && keyDown(GLFW_KEY_DOWN)) || (useWasd && keyDown(GLFW_KEY_S))) { wish.y -= 1.0f; keyMove = true; }
    if (keyMove) {
        if (glm::length(wish) > 0.0f) wish = glm::normalize(wish);
        g_useMouse = false;
    }

    g_mouseWorld = mouseWorldPos();
    double mouseX = 0.0, mouseY = 0.0;
    glfwGetCursorPos(g_window, &mouseX, &mouseY);
    glm::vec2 mouseWindow((float)mouseX, (float)mouseY);
    if (g_mouseReset) {
        g_prevMouseWindow = mouseWindow;
        g_mouseReset = false;
    } else if (!keyMove && glm::length(mouseWindow - g_prevMouseWindow) > 1.0f) {
        g_useMouse = true; // Keyboard input has priority while a movement key is held.
    }
    g_prevMouseWindow = mouseWindow;

    // Mouse steering works in practice and in championship turns alike.

    if (g_useMouse) {
        glm::vec2 d = g_mouseWorld - g_needlePos;
        float len = glm::length(d);
        if (len > 0.04f) wish += glm::normalize(d) * min(len * 1.8f, 1.3f);
    }

    // Needle motion: acceleration followed by damping for smooth movement
    g_needleVel += wish * 20.0f * dt;
    g_needleVel *= expf(-4.0f * dt);
    g_needlePos += g_needleVel * dt;
    g_needlePos.x = clampf(g_needlePos.x, -6.05f, 6.05f);
    g_needlePos.y = clampf(g_needlePos.y, -3.15f, 3.15f);

    float speed = glm::length(g_needleVel);
    if (speed > 0.15f) g_needleDir = atan2f(g_needleVel.y, g_needleVel.x);

    // Thread trail containing recent needle positions
    if (g_threadTrail.empty() || glm::length(g_needlePos - g_threadTrail.back()) > 0.035f) {
        g_threadTrail.push_back(g_needlePos);
        if (g_threadTrail.size() > 70) g_threadTrail.erase(g_threadTrail.begin());
    }

    // Advance stitch progress when the needle is close to the path
    float bestD = 1e9f;
    int bestI = g_progress - 1;
    int hi = min(total - 1, g_progress + (g_champ.active ? 4 : 6));   // Small look-ahead window for stitch detection.
    for (int i = g_progress; i <= hi; ++i) {
        float d = glm::length(g_needlePos - path[(size_t)i]);
        if (d < bestD) { bestD = d; bestI = i; }
    }
    // Advance stitches only while the needle moves forward along the path
    glm::vec2 forward = path[(size_t)min(g_progress, total - 1)] - path[(size_t)g_progress - 1];
    if (g_progress < total && glm::dot(g_needleVel, forward) > 0.0f && bestD < 0.38f && bestI + 1 > g_progress) {
        int gained = (bestI + 1) - g_progress;
        int previousCombo = g_combo;
        bool comboActive = g_comboTimer > 0.0f;
        int finalCombo = comboActive ? min(previousCombo + gained, 99) : gained;
        int perStitch = 10 + min(finalCombo, 20);
        // Record one snapshot per stitch so multi-point frames also undo correctly.
        for (int step = 0; step < gained; ++step) {
            recordUndoSnapshot();
            ++g_progress;
            g_combo = comboActive ? min(previousCombo + step + 1, 99) : step + 1;
            g_comboTimer = 1.2f;
            g_stitchScores.push_back(perStitch);
            g_score += perStitch;
        }
    }

    // Break the thread if the needle remains too far from the path
    if (g_graceTimer <= 0.0f) {
        float md = 1e9f;
        for (int i = 0; i < total; ++i)
            md = min(md, glm::length(g_needlePos - path[(size_t)i]));
        if (md > 0.62f) g_offPathTime += dt;
        else g_offPathTime = max(0.0f, g_offPathTime - dt * 2.5f);
        if (g_offPathTime > 0.85f) breakThread();
        if (g_screen != PLAY) return;   // Stop updating after game over.
    }

    // Collect a golden spool for a 250-point bonus
    for (int i = 0; i < 3; ++i) {
        if (!g_spoolsGot[i] && glm::length(g_needlePos - spoolPos(i)) < 0.40f) {
            g_spoolsGot[i] = true;               // Mark the spool as collected.
            g_score += 250;
            g_comboTimer = 1.2f;                 // Refresh the combo timer as well.
            g_spoolMsgPos = spoolPos(i);
            g_spoolMsgValue = 250;
            g_spoolMsgTimer = 1.0f;
        }
    }

    if (g_champ.active) champTrack(dt);   // Accuracy, clock, and end of turn.
    else if (g_screen == PLAY && g_progress >= total) {
        g_screen = CELEBRATE;
        g_celebrateTime = 0.0f;
    }
}

void handleDiscreteKeys() {
    switch (g_screen) {
    case MENU:
        if (keyPressed(GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(g_window, true);
        else if (keyPressed(GLFW_KEY_H)) g_screen = HELP;
        else if (keyPressed(GLFW_KEY_ENTER) || keyPressed(GLFW_KEY_C)) startChampionship();
        else {
            for (int i = 0; i < (int)g_levels.size() && i < 9; ++i)
                if (keyPressed(GLFW_KEY_1 + i)) startLevel(i);
        }
        break;
    case HELP:
        if (keyPressed(GLFW_KEY_ESCAPE) || keyPressed(GLFW_KEY_H)) g_screen = MENU;
        break;
    case TURN_INTRO:
    case LEVEL_RESULT:
    case FINAL_RESULT:
        champKeys();
        break;
    case PLAY:
        if (g_champ.active) { champKeys(); break; }
        if (keyPressed(GLFW_KEY_ESCAPE)) g_screen = MENU;
        else if (keyPressed(GLFW_KEY_R)) loadLevel(g_levelIndex);
        else if (keyPressed(GLFW_KEY_U) || keyPressed(GLFW_KEY_BACKSPACE)) {
            undoStitch();
        }
        break;
    case CELEBRATE:
        if (g_champ.active) { champKeys(); break; }
        if ((keyPressed(GLFW_KEY_ENTER) || keyPressed(GLFW_KEY_SPACE) || mouseClicked()) && g_celebrateTime > 0.9f) {
            if (g_levelIndex + 1 < (int)g_levels.size()) startLevel(g_levelIndex + 1);
            else { loadLevel(0); g_screen = MENU; }
        } else if (keyPressed(GLFW_KEY_ESCAPE)) g_screen = MENU;
        break;
    case GAMEOVER:
        if (keyPressed(GLFW_KEY_ENTER) || keyPressed(GLFW_KEY_R) || mouseClicked()) startLevel(g_levelIndex);
        else if (keyPressed(GLFW_KEY_ESCAPE)) g_screen = MENU;
        break;
    }
}

// ===== drawing_2d.cpp ====================================================
/*
 * STITCH IT ALIVE!
 * Fabric, stitch path, needle, and two-dimensional board drawing.
 */


void drawMiniFlower(glm::vec2 c, float s, const glm::vec4& petal, const glm::vec4& center) {
    for (int k = 0; k < 6; ++k) {
        float a = k * PI / 3.0f;
        glm::vec2 pc = c + glm::vec2(cosf(a), sinf(a)) * s * 0.85f;
        bEllipse(pc, s * 0.58f, s * 0.32f, a, petal, 18);
    }
    bDisc(c, s * 0.42f, center, 18);
}

void drawFabricBase(bool leftFlower) {
    glm::mat4 mvp = boardMVP();
    // Apply the woven-cloth texture over the entire quilt
    bQuadUV({-6.4f, -3.6f}, {6.4f, -3.6f}, {6.4f, 3.6f}, {-6.4f, 3.6f},
            {0, 0}, {6, 0}, {6, 3.4f}, {0, 3.4f}, glm::vec4(1.0f));
    flushBatch(mvp, true, g_texCloth);

    // Apply a soft vertical gradient over the cloth, from light at the top to warm at the bottom
    for (int i = 0; i < 12; ++i) {
        float gt = i / 11.0f;
        float cy = 3.3f - i * 0.6f;
        glm::vec4 gc = mixCol(glm::vec4(1.0f, 0.99f, 0.94f, 0.10f), glm::vec4(0.92f, 0.76f, 0.52f, 0.10f), gt);
        bRectC({0, cy}, {6.4f, 0.31f}, gc);
    }

    glm::vec4 maroon = col(PAL_CRIMSON);
    glm::vec4 gold = col(PAL_GOLD);
    glm::vec4 cream = col(250, 240, 214);
    // Draw the border strips
    bRectC({0, 3.32f}, {6.4f, 0.28f}, maroon);
    bRectC({0, -3.32f}, {6.4f, 0.28f}, maroon);
    bRectC({-6.12f, 0}, {0.28f, 3.6f}, maroon);
    bRectC({6.12f, 0}, {0.28f, 3.6f}, maroon);
    // Draw the inner gold line
    bRectOutline({-5.72f, -3.02f}, {5.72f, 3.02f}, 0.045f, gold);
    // Draw running stitches along the border
    for (float x = -5.85f; x < 5.7f; x += 0.45f) {
        bLine({x, 3.32f}, {x + 0.22f, 3.32f}, 0.06f, cream);
        bLine({x, -3.32f}, {x + 0.22f, -3.32f}, 0.06f, cream);
    }
    for (float y = -3.05f; y < 2.95f; y += 0.45f) {
        bLine({-6.12f, y}, {-6.12f, y + 0.22f}, 0.06f, cream);
        bLine({6.12f, y}, {6.12f, y + 0.22f}, 0.06f, cream);
    }
    // Draw small flowers on the left and right edges
    if (leftFlower) drawMiniFlower({-5.45f, 0.0f}, 0.42f, col({220, 90, 120}), col(240, 190, 70));
    drawMiniFlower({5.45f, 0.0f}, 0.42f, col(90, 160, 220), col(240, 190, 70));
    flushBatch(mvp, false, 0);
}

void drawPathAndNeedle() {
    if (g_levels.empty()) return;
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    const vector<glm::vec2>& path = L.path;
    int total = (int)path.size();
    glm::vec4 thread = col(L.thread);
    glm::vec4 gold = col(PAL_GOLD);

    // Draw the remaining dashed path as faint red-gray dots
    for (int i = g_progress; i < total; i += 2)
        bDisc(path[(size_t)i], 0.05f, glm::vec4(0.78f, 0.42f, 0.38f, 0.75f), 10);

    // Draw completed stitches using a dash-gap running-stitch pattern
    for (int i = 1; i < g_progress; ++i) {
        if (i % 2 == 0) continue;
        glm::vec2 a = path[(size_t)i - 1], b = path[(size_t)i];
        glm::vec2 d = b - a;
        float l = glm::length(d);
        if (l < 1e-6f) continue;
        d /= l;
        // Add a small shadow beneath each stitch to suggest thread depth
        glm::vec2 soff(0.0f, -0.018f);
        bLine(a - d * 0.03f + soff, b + d * 0.03f + soff, 0.125f, glm::vec4(0.45f, 0.28f, 0.20f, 0.55f));
        bLine(a - d * 0.03f, b + d * 0.03f, 0.09f, thread);
    }

    // Draw checkpoint rings at 25 percent intervals
    for (int q = 1; q < 4; ++q) {
        int idx = total * q / 4;
        if (idx >= total) continue;
        glm::vec4 c = (g_progress > idx) ? gold : glm::vec4(0.62f, 0.46f, 0.30f, 0.85f);
        bRing(path[(size_t)idx], 0.17f, 0.05f, c, 24);
    }

    // Draw golden spools; touching one awards a 250-point bonus
    for (int i = 0; i < 3; ++i) {
        if (g_spoolsGot[i]) continue;
        glm::vec2 sp = spoolPos(i);
        float pr = 0.20f + 0.04f * sinf(g_tNow * 4.0f + i * 2.0f);
        bRing(sp, pr, 0.055f, gold, 28);
        bDisc(sp, 0.075f, col(PAL_CRIMSON), 14);
    }

    // Draw a pulsing target ring around the next stitch
    if (g_progress < total) {
        float r = 0.17f + 0.045f * sinf(g_tNow * 5.0f);
        bRing(path[(size_t)g_progress], r, 0.05f, gold, 28);
    }
    // Draw a green ring around the starting point
    if (g_progress < 8) bRing(path[0], 0.22f, 0.05f, col(70, 190, 90), 28);

    // Draw the loose thread behind the needle and change its color as the thread becomes taut
    float warn = clampf(g_offPathTime / 0.85f, 0.0f, 1.0f);
    glm::vec4 trailCol = mixCol(thread, glm::vec4(1.0f, 0.15f, 0.10f, 1.0f), warn);
    for (size_t i = 1; i < g_threadTrail.size(); ++i)
        bLine(g_threadTrail[i - 1], g_threadTrail[i], 0.05f, trailCol);

    // Draw the needle as a silver triangle with an eye ring, oriented along its direction of motion
    glm::vec2 np = g_needlePos;
    if (warn > 0.3f) np += glm::vec2(sinf(g_tNow * 70.0f), cosf(g_tNow * 63.0f)) * 0.035f * warn;
    glm::vec2 dir(cosf(g_needleDir), sinf(g_needleDir));
    glm::vec2 perp(-dir.y, dir.x);
    auto needleTri = [&](glm::vec2 off, const glm::vec4& c) {
        glm::vec2 tip = np + off + dir * 0.55f;
        glm::vec2 b1 = np + off - dir * 0.38f + perp * 0.095f;
        glm::vec2 b2 = np + off - dir * 0.38f - perp * 0.095f;
        bTri(tip, b1, b2, c);
    };
    needleTri({0.05f, -0.06f}, glm::vec4(0.0f, 0.0f, 0.0f, 0.25f));   // Soft shadow.
    if (!in3D()) needleTri({0.0f, 0.0f}, col(205, 212, 224));                      // Steel needle body.
    glm::vec2 eye = np - dir * 0.20f;
    bEllipseRing(eye, 0.075f, 0.075f, 0.0f, 0.04f, col(90, 96, 110), 18);
    bLine(eye, np - dir * 0.38f, 0.045f, thread);

    // Display the combo counter near the needle
    if (g_combo >= 2 && g_comboTimer > 0.0f) {
        char cbuf[32];
        snprintf(cbuf, sizeof(cbuf), "COMBO X%d", min(g_combo, 99));
        drawTextCentered(cbuf, np.x, np.y + 0.52f, 0.042f, gold);
    }
    // Display a bonus pop-up at the collected spool
    if (g_spoolMsgTimer > 0.0f) {
        char sbuf[32];
        snprintf(sbuf, sizeof(sbuf), "+%d", g_spoolMsgValue);
        float rise = (1.0f - g_spoolMsgTimer) * 0.3f;
        drawTextCentered(sbuf, g_spoolMsgPos.x, g_spoolMsgPos.y + 0.35f + rise, 0.055f, gold);
    }

    flushBatch(boardMVP(), false, 0);
    drawCourseShapes();
    if (in3D()) drawBoard3D();
}

// ===== hud.cpp ===========================================================
/*
 * STITCH IT ALIVE!
 * Gameplay heads-up display and player status panels.
 */


void drawHUD() {
    if (g_levels.empty()) return;
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    int total = (int)L.path.size();
    int percent = (int)(100.0f * (g_progress - 1) / max(1, total - 1));
    glm::vec4 gold = col(PAL_GOLD);
    glm::vec4 cream = col(250, 240, 214);
    glm::vec4 panelCol(0.16f, 0.10f, 0.10f, 0.72f);
    char buf[96];

    glm::vec4 shadowCol(0.30f, 0.20f, 0.16f, 0.28f);
    // Draw the left panel with level and stitching percentage, including a soft shadow
    bRectC({-4.31f, 2.97f}, {1.92f, 0.55f}, shadowCol);
    bRectC({-4.35f, 3.02f}, {1.92f, 0.55f}, panelCol);
    bRectOutline({-6.27f, 2.47f}, {-2.43f, 3.57f}, 0.04f, gold);
    snprintf(buf, sizeof(buf), "LEVEL %d: %s", g_levelIndex + 1, L.title.c_str());
    if (L.title.size() > 9) snprintf(buf, sizeof(buf), "%s", L.title.c_str()); // Long names stay large.
    drawText(buf, -6.08f, 3.32f, fitScale(buf, 0.052f, 3.5f), cream);
    snprintf(buf, sizeof(buf), "STITCHED %d%%", percent);
    drawText(buf, -6.08f, 2.82f, 0.052f, mixCol(col(L.thread), glm::vec4(1.0f), 0.35f));

    // Draw the right panel with lives represented by small needles and an undo hint
    bRectC({4.59f, 2.97f}, {1.72f, 0.55f}, shadowCol);
    bRectC({4.55f, 3.02f}, {1.72f, 0.55f}, panelCol);
    bRectOutline({2.83f, 2.47f}, {6.27f, 3.57f}, 0.04f, gold);
    drawText("LIVES", 3.02f, 3.32f, 0.052f, cream);
    for (int i = 0; i < g_lives; ++i) {
        glm::vec2 base(4.55f + i * 0.58f, 3.22f);
        float a = -0.7f;
        glm::vec2 dir(cosf(a), sinf(a)), perp(-dir.y, dir.x);
        bTri(base + dir * 0.20f, base - dir * 0.15f + perp * 0.05f, base - dir * 0.15f - perp * 0.05f,
             col(205, 212, 224));
    }
    drawText(!g_champ.active ? "U: UNDO" : g_champ.player == 0 ? "Q: UNDO" : "BKSP: UNDO",
             3.02f, 2.82f, 0.042f, col(230, 220, 200));

    // Draw the central progress bar
    float bw = 3.4f;
    glm::vec2 bc(0.15f, 3.22f);
    bRectC(bc + glm::vec2(0.04f, -0.05f), {bw * 0.5f, 0.13f}, shadowCol); // Progress-bar shadow.
    bRectC(bc, {bw * 0.5f, 0.13f}, panelCol);
    float pw = bw * (g_progress - 1) / (float)max(1, total - 1);
    if (pw > 0.03f) bRectC({bc.x - bw * 0.5f + pw * 0.5f, bc.y}, {pw * 0.5f, 0.09f}, col(L.thread));
    bRectOutline(bc - glm::vec2(bw * 0.5f, 0.13f), bc + glm::vec2(bw * 0.5f, 0.13f), 0.035f, gold);
    snprintf(buf, sizeof(buf), "SCORE %d", g_score);
    bRectC({bc.x, 2.70f}, {1.15f, 0.19f}, panelCol); // Dark backing keeps the score readable.
    drawTextCentered(buf, bc.x, 2.81f, 0.046f, gold);

    // Draw the bottom control hints
    bRectC({0, -3.20f}, {6.35f, 0.17f}, glm::vec4(0.12f, 0.07f, 0.07f, 0.88f));
    const char* moveHint = !g_champ.active ? "MOUSE: MOVE NEEDLE  (KEYS ALSO WORK)"
                         : g_champ.player == 0 ? "MOUSE: MOVE NEEDLE, Q UNDO"
                                               : "MOUSE: MOVE NEEDLE, BACKSPACE UNDO";
    drawText(moveHint, -6.20f, -3.09f, 0.042f, cream);
    drawTextRight(g_champ.active ? "V: 2D/3D - ESC: PAUSE" : "R RESTART - ESC MENU", 6.20f, -3.09f, 0.042f, cream);

    // Display a warning when the needle moves away from the path
    if (g_offPathTime > 0.25f && (int)(g_tNow * 3.0f) % 2 == 0)
        drawTextCentered("THREAD TAUT! BACK TO THE LINE!", 0.0f, 2.58f, 0.062f, col(215, 40, 35));

    // Display the level introduction banner
    if (g_levelTime < 2.2f && !g_champ.active) { // The match has its own ready screen.
        bRectC({0, 1.55f}, {4.6f, 0.45f}, glm::vec4(0.97f, 0.92f, 0.80f, 0.92f));
        bRectOutline({-4.6f, 1.10f}, {4.6f, 2.00f}, 0.045f, col(PAL_CRIMSON));
        snprintf(buf, sizeof(buf), "LEVEL %d - %s", g_levelIndex + 1, L.title.c_str());
        drawTextCentered(buf, 0.0f, 1.78f, 0.075f, col(PAL_CRIMSON));
        drawTextCentered(L.hint, 0.0f, 1.38f, fitScale(L.hint, 0.038f, 8.8f), col(60, 60, 60));
    }

    // Display a red flash when the thread breaks
    if (g_flashTimer > 0.0f)
        bRectC({0, 0}, {6.4f, 3.6f}, glm::vec4(1.0f, 0.15f, 0.10f, clampf(g_flashTimer, 0.0f, 0.6f) * 0.55f));

    flushBatch(ortho2D(), false, 0);
}

// ===== primitives.cpp ====================================================
/*
 * STITCH IT ALIVE!
 * Midpoint circle, Bresenham line, and required OpenGL primitive demonstrations.
 */


void midpointCircle(glm::vec2 c, int r, float unit, const glm::vec4& color) {
    int x = 0, y = r, d = 1 - r;
    while (x <= y) {
        const glm::ivec2 q[8] = {{x, y}, {y, x}, {-x, y}, {-y, x}, {x, -y}, {y, -x}, {-x, -y}, {-y, -x}};
        for (const auto& k : q) bVert(c + glm::vec2(k) * unit, color, {0, 0});
        if (d < 0) d += 2 * x + 3;
        else { d += 2 * (x - y) + 5; --y; }
        ++x;
    }
}

void bresenham(glm::vec2 a, glm::vec2 b, float unit, const glm::vec4& color) {
    int x = (int)lround(a.x / unit), y = (int)lround(a.y / unit);
    int x1 = (int)lround(b.x / unit), y1 = (int)lround(b.y / unit);
    int dx = abs(x1 - x), dy = -abs(y1 - y), sx = x < x1 ? 1 : -1, sy = y < y1 ? 1 : -1, err = dx + dy;
    while (true) {
        bVert(glm::vec2(x, y) * unit, color, {0, 0});
        if (x == x1 && y == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x += sx; }
        if (e2 <= dx) { err += dx; y += sy; }
    }
}

void drawCourseShapes() {
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    glm::mat4 mvp = boardMVP();
    glm::vec4 dark = col(120, 40, 50), gold = col(PAL_GOLD);
    glPointSize(3.0f);

    // GL_POINTS: Bresenham guide to the next stitch and midpoint circle at the start
    if (g_progress < (int)L.path.size()) bresenham(g_needlePos, L.path[(size_t)g_progress], 0.09f, dark);
    midpointCircle(L.path[0], 10, 0.03f, dark);
    flushBatch(mvp, false, 0, GL_POINTS);

    // GL_LINES: one big cross stitch for every life left
    for (int n = 0; n < g_lives; ++n) {
        float x = 3.2f + n * 0.4f;
        bVert({x, -2.9f}, dark, {0, 0}); bVert({x + 0.2f, -2.7f}, dark, {0, 0});
        bVert({x, -2.7f}, dark, {0, 0}); bVert({x + 0.2f, -2.9f}, dark, {0, 0});
    }
    flushBatch(mvp, false, 0, GL_LINES);

    // GL_LINE_STRIP: fine center line of the loose thread
    for (const auto& p : g_threadTrail) bVert(p, dark, {0, 0});
    flushBatch(mvp, false, 0, GL_LINE_STRIP);

    // GL_LINE_LOOP: warning frame, turns red when the needle leaves the line
    float nearest = 100.0f;
    for (const auto& p : L.path) nearest = fminf(nearest, glm::length(p - g_needlePos));
    glm::vec4 frame = nearest > 0.45f ? col(255, 0, 0) : dark;
    for (glm::vec2 p : {glm::vec2(-5.6f, -2.95f), glm::vec2(5.6f, -2.95f), glm::vec2(5.6f, 2.95f), glm::vec2(-5.6f, 2.95f)})
        bVert(p, frame, {0, 0});
    flushBatch(mvp, false, 0, GL_LINE_LOOP);

    // GL_TRIANGLE_STRIP: clean gold ribbon along the lower border.
    // Two vertices at each x position define a constant-width strip.
    int done = 24 * g_progress / (int)L.path.size(); // ribbon grows with progress
    for (int i = 0; i <= done; ++i) {
        float x = -4.8f + i * 0.4f;
        bVert({x, -3.50f}, gold, {0, 0});
        bVert({x, -3.30f}, gold, {0, 0});
    }
    flushBatch(mvp, false, 0, GL_TRIANGLE_STRIP);

    // GL_TRIANGLE_FAN and 2D transformations: a star that translates, rotates, and scales
    glm::mat4 T = glm::translate(glm::mat4(1.0f), glm::vec3(-5.2f, -2.4f, 0.0f));
    glm::mat4 R = glm::rotate(glm::mat4(1.0f), g_tNow, glm::vec3(0.0f, 0.0f, 1.0f));
    glm::mat4 S = glm::scale(glm::mat4(1.0f), glm::vec3(0.25f + 0.07f * (g_spoolsGot[0] + g_spoolsGot[1] + g_spoolsGot[2]) + 0.03f * sinf(g_tNow * 3.0f)));
    bVert({0, 0}, gold, {0, 0});
    for (int i = 0; i <= 10; ++i) {
        float a = i * PI / 5.0f, r = i % 2 ? 0.45f : 1.0f;
        bVert({cosf(a) * r, sinf(a) * r}, dark, {0, 0});
    }
    flushBatch(mvp * T * R * S, false, 0, GL_TRIANGLE_FAN);
}

// ===== drawing_3d.cpp ====================================================
/*
 * STITCH IT ALIVE!
 * Lit mesh rendering and the interactive three-dimensional board.
 */


void drawLit(const Mesh& mesh, const glm::mat4& model, const glm::vec3& tint,
                    GLuint tex, float specular) {
    glm::mat4 placed = g_sceneXform * model;
    g_lit.use();
    g_lit.setMat4("model", placed);
    g_lit.setMat4("view", g_view);
    g_lit.setMat4("proj", g_proj);
    // Celebration objects may have zero scale during their first animation frame.
    // Avoid inverting a singular matrix; use the identity matrix as a safe fallback.
    glm::mat4 normalMatrix(1.0f);
    if (fabsf(glm::determinant(placed)) > 1e-6f)
        normalMatrix = glm::transpose(glm::inverse(placed));
    g_lit.setMat4("normalMatrix", normalMatrix);
    g_lit.setVec3("uTint", tint);
    g_lit.setVec3("uLightPos", glm::vec3(2.5f, 3.5f, 0.5f));
    g_lit.setVec3("uLightColor", glm::vec3(1.0f, 0.95f, 0.85f));
    g_lit.setVec3("uViewPos", g_camPos);
    g_lit.setFloat("uAmbient", g_ambientOn ? 0.45f : 0.0f);
    g_lit.setFloat("uDiffuse", g_diffuseOn ? 1.05f : 0.0f);
    g_lit.setFloat("uSpecular", g_specularOn ? specular : 0.0f);
    g_lit.setFloat("uShininess", 36.0f);
    g_lit.setBool("uUseTexture", tex != 0);
    g_lit.setInt("uTexture", 0);
    if (tex) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
    }
    mesh.draw();
}

void drawShape(const Mesh& shape, glm::mat4 parentTrans, glm::vec3 pos, float rotZ, glm::vec3 sc, glm::vec3 color) {
    glm::mat4 translateMatrix = glm::translate(parentTrans, pos);
    glm::mat4 rotateZMatrix = glm::rotate(translateMatrix, rotZ, glm::vec3(0.0f, 0.0f, 1.0f));
    glm::mat4 model = glm::scale(rotateZMatrix, sc);
    drawLit(shape, model, color, g_texNoise, 0.6f);
}

void drawBoard3D() {
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    g_view = board_camera.createViewMatrix();
    g_proj = boardProj();
    g_camPos = board_camera.eye;
    glEnable(GL_DEPTH_TEST);
    glClear(GL_DEPTH_BUFFER_BIT);
    glm::mat4 I(1.0f);
    glm::vec3 thread = glm::vec3(col(L.thread)), gold(1.9f, 1.4f, 0.25f), steel(0.8f, 0.83f, 0.9f);

    for (int i = 1; i < g_progress; i += 2) { // Raised stitches.
        glm::vec2 a = L.path[(size_t)i - 1], b = L.path[(size_t)i], m = (a + b) * 0.5f, d = b - a;
        drawShape(g_sphere, I, glm::vec3(m, 0.05f), atan2f(d.y, d.x), glm::vec3(glm::length(d) * 0.6f, 0.07f, 0.09f), thread);
    }
    for (int i = 0; i < 3; ++i) { // Golden spools: cube base and spinning sphere.
        if (g_spoolsGot[i]) continue;
        glm::vec2 p = spoolPos(i);
        // A real spool: two gold flanges, a wound-thread core, and a knob that bobs.
        glm::mat4 spool = glm::translate(I, glm::vec3(p, 0.30f + 0.04f * sinf(g_tNow * 3.0f + i)));
        spool = glm::rotate(spool, 0.55f, glm::vec3(1.0f, 0.0f, 0.0f));
        spool = glm::rotate(spool, g_tNow * 1.5f, glm::vec3(0.0f, 0.0f, 1.0f));
        drawLit(g_cylinder, spool * Tm(0, 0, -0.17f) * Sm(0.40f, 0.40f, 0.07f), gold, g_texNoise, 0.9f);
        drawLit(g_cylinder, spool * Sm(0.25f, 0.25f, 0.30f), thread, g_texCloth, 0.3f);
        drawLit(g_cylinder, spool * Tm(0, 0, 0.17f) * Sm(0.40f, 0.40f, 0.07f), gold, g_texNoise, 0.9f);
        drawLit(g_sphere, spool * Tm(0.10f, 0, 0.23f) * Sm(0.06f), gold, g_texNoise, 0.9f);
    }
    // Build the needle from a parent transform with two child objects
    glm::mat4 needle = glm::translate(I, glm::vec3(g_needlePos, 0.25f));
    needle = glm::rotate(needle, g_needleDir, glm::vec3(0.0f, 0.0f, 1.0f));
    drawShape(g_sphere, needle, glm::vec3(0.05f, 0, 0), 0.0f, glm::vec3(0.48f, 0.07f, 0.07f), steel);
    drawShape(g_sphere, needle, glm::vec3(-0.45f, 0, 0), 0.0f, glm::vec3(0.12f), thread);

    // sewing things on the four corners: pin cushions with turning pins
    for (int c = 0; c < 4; ++c) {
        glm::mat4 corner = glm::translate(I, glm::vec3(c % 2 ? 5.9f : -5.9f, c / 2 ? 3.0f : -2.9f, 0.2f));
        drawShape(g_cube, corner, glm::vec3(0.0f), 0.0f, glm::vec3(0.3f), glm::vec3(0.45f, 0.22f, 0.08f));
        drawShape(g_sphere, corner, glm::vec3(0, 0, 0.35f), 0.0f, glm::vec3(0.32f, 0.32f, 0.24f), glm::vec3(0.85f, 0.08f, 0.2f));
        glm::mat4 pins = glm::rotate(corner, g_tNow, glm::vec3(0.0f, 0.0f, 1.0f)); // child of corner
        for (int k = -1; k <= 1; k += 2)
            drawShape(g_sphere, pins, glm::vec3(k * 0.2f, 0, 0.66f), 0.0f, glm::vec3(0.09f), gold);
    }
    glDisable(GL_DEPTH_TEST);
}

void drawSceneGround() {
    if (!g_sceneDecor) return;
    drawLit(g_plane, Tm(0, -1.3f, 0) * Rxm(-PI * 0.5f) * Sm(16, 10, 1), glm::vec3(1.0f), g_texCloth, 0.03f);
}

void drawBlobShadow(float x, float z, float sx, float sz) {
    if (!g_sceneDecor) return;
    drawLit(g_sphere, Tm(x, -1.27f, z) * Sm(sx, 0.06f, sz), glm::vec3(0.80f, 0.73f, 0.60f), g_texNoise, 0.0f);
}

// ===== celebration_nature.cpp ============================================
/*
 * STITCH IT ALIVE!
 * Flower and fish celebration scenes and shared celebration particles.
 */


void drawCelebrationParticles(float t) {
    if (!g_sceneDecor) return;
    // Draw a rotating embroidery hoop and a ring of sparkles beneath the animated object
    for (int i = 0; i < 64; ++i) {
        float a = i * PI / 32.0f + t * 0.3f;
        drawShape(g_sphere, glm::mat4(1.0f), glm::vec3(cosf(a) * 2.6f, -1.22f, sinf(a) * 1.5f), 0.0f,
                  glm::vec3(0.09f), i % 4 ? glm::vec3(0.75f, 0.42f, 0.16f) : glm::vec3(0.75f, 0.08f, 0.2f));
    }
    for (int i = 0; i < 10; ++i) {
        float a = i * PI / 5.0f - t * 0.8f, pulse = 0.04f + 0.03f * sinf(t * 5.0f + i);
        drawShape(g_cube, glm::mat4(1.0f), glm::vec3(cosf(a) * 2.6f, -0.85f + 0.15f * sinf(t * 2.0f + i), sinf(a) * 1.5f),
                  t * 3.0f, glm::vec3(pulse * 2.0f), glm::vec3(1.0f, 0.95f, 0.6f));
    }
    for (int i = 0; i < 36; ++i) {
        float off = fmodf(i * 0.618f, 1.0f);
        float cyc = fmodf(t * 0.30f + off, 1.0f);          // Normalized falling-animation cycle from 0 to 1.
        float x = -2.6f + fmodf(i * 1.37f, 5.2f) + 0.25f * sinf(t * 2.0f + i);
        float z = -0.8f + fmodf(i * 0.91f, 1.6f);
        float y = 2.4f - cyc * 3.6f;
        float s = 0.045f + 0.025f * (0.5f + 0.5f * sinf(t * 3.0f + i * 1.7f));
        glm::vec3 tint = (i % 3 == 0) ? glm::vec3(0.98f, 0.78f, 0.25f)   // Gold particle color.
                       : (i % 3 == 1) ? glm::vec3(0.25f, 0.85f, 0.78f)   // Teal particle color.
                                      : glm::vec3(0.96f, 0.55f, 0.65f);  // Pink particle color.
        drawLit(g_sphere, Tm(x, y, z) * Sm(s), tint, g_texNoise, 0.6f);
    }
}

void drawAliveFlower(float t) {
    float bloom = smoothstepf(g_celebrateTime / 1.6f);
    float sway = sinf(t * 0.9f) * 0.06f;
    glm::mat4 base = Tm(0, -1.3f, 0) * Rzm(sway);
    glm::vec3 head(-2.35f * sinf(sway), -1.3f + 2.35f * cosf(sway), 0);

    drawSceneGround();
    drawCelebrationParticles(t);
    drawBlobShadow(0, 0, 0.95f, 0.50f);

    // Stem represented by a stretched cube and two leaves represented by flattened spheres
    drawLit(g_cube, base * Tm(0, 1.18f, 0) * Sm(0.14f, 2.35f, 0.14f), glm::vec3(0.12f, 0.62f, 0.22f), g_texNoise);
    for (int s = -1; s <= 1; s += 2) {
        glm::mat4 leaf = base * Tm(0, 0.95f, 0) * Rzm(-s * 0.70f) * Tm(s * 0.30f, 0, 0) * Sm(0.30f, 0.60f, 0.10f);
        drawLit(g_sphere, leaf, glm::vec3(0.24f, 0.80f, 0.28f), g_texNoise);
    }

    // Eight flattened sphere petals arranged radially around the head, with slow rotation and a gentle pulse
    float spin = t * 0.25f;
    float pulse = 1.0f + 0.05f * sinf(t * 2.0f);
    for (int i = 0; i < 8; ++i) {
        float a = spin + i * PI * 0.25f;
        glm::mat4 petal = Tm3(head) * Rzm(a) * Tm(0.62f * bloom * pulse, 0, 0) * Rzm(-PI * 0.5f) *
                          Sm(0.36f * bloom * pulse, 0.52f * bloom * pulse, 0.11f);
        glm::vec3 tint = (i % 2 == 0) ? glm::vec3(0.96f, 0.08f, 0.45f) : glm::vec3(1.00f, 0.30f, 0.55f);
        drawLit(g_sphere, petal, tint, g_texNoise, 0.5f);
    }
    // Inner ring of smaller petals with a layered appearance and delayed opening
    float bloom2 = smoothstepf((g_celebrateTime - 0.35f) / 1.4f);
    for (int i = 0; i < 6; ++i) {
        float a = spin + i * PI * (1.0f / 3.0f) + PI / 6.0f;
        glm::mat4 petal2 = Tm3(head + glm::vec3(0, 0, 0.08f)) * Rzm(a) * Tm(0.42f * bloom2 * pulse, 0, 0) * Rzm(-PI * 0.5f) *
                           Sm(0.26f * bloom2 * pulse, 0.38f * bloom2 * pulse, 0.09f);
        drawLit(g_sphere, petal2, glm::vec3(1.00f, 0.56f, 0.20f), g_texNoise, 0.5f);
    }
    // Draw the yellow spherical center of the flower
    drawLit(g_sphere, Tm3(head) * Sm(0.45f * bloom, 0.45f * bloom, 0.30f),
            glm::vec3(1.00f, 0.86f, 0.05f), g_texNoise, 0.6f);
}

void drawAliveFish(float t) {
    drawSceneGround();
    drawCelebrationParticles(t);

    float ft = t * 0.5f;
    glm::vec3 fp(cosf(ft) * 2.6f, 0.55f + sinf(t * 1.3f) * 0.22f, sinf(ft) * 1.15f);
    glm::vec2 vel(-sinf(ft) * 2.6f, cosf(ft) * 1.15f);
    float heading = atan2f(-vel.y, vel.x);
    float bob = sinf(t * 2.0f) * 0.08f;
    float appear = smoothstepf(g_celebrateTime / 1.2f);

    drawBlobShadow(fp.x, fp.z, 0.85f, 0.45f);

    glm::mat4 fish = Tm3(fp) * Rym(heading) * Rzm(bob + 0.06f * sinf(t * 3.1f)) * Sm(appear); // Add a gentle body sway to the vertical bob.
    glm::vec3 orange(1.00f, 0.42f, 0.04f);
    glm::vec3 orangeDark(0.92f, 0.10f, 0.22f);

    drawLit(g_sphere, fish * Sm(0.98f, 0.52f, 0.36f), orange, g_texNoise, 0.55f);
    // Scale details represented by small flattened spheres on both sides of the body
    for (int s2 = -1; s2 <= 1; s2 += 2) {
        for (int ix = -2; ix <= 2; ++ix) {
            for (int iy = -1; iy <= 1; ++iy) {
                float sx = ix * 0.32f, sy = iy * 0.22f + 0.05f;
                float inside = 1.0f - (sx * sx) / (0.98f * 0.98f) - (sy * sy) / (0.52f * 0.52f);
                if (inside <= 0.05f) continue;
                float sz = 0.36f * sqrtf(inside) + 0.01f;
                drawLit(g_sphere, fish * Tm(sx, sy, s2 * sz) * Sm(0.09f, 0.07f, 0.03f),
                        glm::vec3(1.00f, 0.80f, 0.08f), g_texNoise, 0.4f);
            }
        }
    }
    // Animate the tail from side to side
    float wig = sinf(t * 6.0f) * 0.55f; // Tail wag amplitude.
    drawLit(g_pyramid, fish * Tm(-0.92f, 0, 0) * Rym(wig) * Tm(-0.30f, 0, 0) * Rzm(PI * 0.5f) * Sm(0.65f, 0.95f, 0.12f),
            orangeDark, g_texNoise, 0.5f);
    // Draw the lower tail lobe to form a forked tail
    drawLit(g_pyramid, fish * Tm(-0.92f, -0.16f, 0) * Rym(wig) * Tm(-0.28f, -0.10f, 0) * Rzm(PI * 0.5f - 0.55f) * Sm(0.48f, 0.68f, 0.11f),
            orangeDark, g_texNoise, 0.5f);
    // Draw the top fin
    drawLit(g_pyramid, fish * Tm(0.0f, 0.48f, 0) * Sm(0.62f, 0.55f, 0.10f), orangeDark, g_texNoise, 0.5f);
    // Draw the side fins
    for (int s = -1; s <= 1; s += 2)
        drawLit(g_pyramid, fish * Tm(0.25f, -0.12f, s * 0.30f) * Rxm(s * 1.2f) * Sm(0.38f, 0.58f, 0.08f),
                orangeDark, g_texNoise, 0.5f);
    // Draw the eyes
    for (int s = -1; s <= 1; s += 2)
        drawLit(g_sphere, fish * Tm(0.60f, 0.14f, s * 0.27f) * Sm(0.10f), glm::vec3(0.08f), g_texNoise, 0.8f);

    // Draw bubbles rising from the head
    for (int i = 0; i < 6; ++i) {
        float ph = fmodf(t * 0.14f + i / 6.0f, 1.0f);
        glm::vec3 local(0.95f + ph * 0.55f, ph * 1.05f, 0.12f * sinf((float)i * 2.1f));
        float bs = 0.06f + ph * 0.08f;
        drawLit(g_sphere, fish * Tm3(local) * Sm(bs), glm::vec3(0.40f, 0.88f, 1.00f), g_texNoise, 0.9f);
    }
}

// Level 5 finale: every motif of the Nakshi Kantha comes alive together.
void drawAliveKantha(float t) {
    drawSceneGround();
    drawCelebrationParticles(t);
    g_sceneDecor = false;
    auto place = [t](void (*scene)(float), float x, float y, float z, float s) {
        g_sceneXform = Tm(x, y, z) * Sm(s);
        scene(t);
    };
    place(drawAliveFlower, -3.1f, -0.50f, 0.2f, 0.62f);
    place(drawAliveHeart, 0.0f, -0.55f, 0.6f, 0.55f);
    place(drawAliveFish, 1.2f, -0.55f, 1.0f, 0.45f);
    place(drawAliveBird, 2.3f, 0.75f, -0.6f, 0.55f);
    place(drawAliveButterfly, -0.4f, 1.15f, -0.9f, 0.55f);
    g_sceneXform = glm::mat4(1.0f);
    g_sceneDecor = true;
}

// ===== celebration_creatures.cpp =========================================
/*
 * STITCH IT ALIVE!
 * Butterfly, heart, and bird celebration scenes.
 */


void drawAliveButterfly(float t) {
    drawSceneGround();
    drawCelebrationParticles(t);

    float appear = smoothstepf(g_celebrateTime / 1.2f);
    float hoverY = 0.75f + sinf(t * 1.6f) * 0.15f;
    float yaw = sinf(t * 0.4f) * 0.35f;
    glm::mat4 root = Tm(0, hoverY, 0) * Rym(yaw) * Sm(appear);

    float shadowScale = clampf(1.15f - (hoverY - 0.6f) * 0.8f, 0.65f, 1.1f);
    drawBlobShadow(0, 0, shadowScale, shadowScale * 0.75f);

    // Draw the body and head
    drawLit(g_sphere, root * Sm(0.18f, 0.74f, 0.18f), glm::vec3(0.30f, 0.20f, 0.14f), g_texNoise);
    drawLit(g_sphere, root * Tm(0, 0.82f, 0) * Sm(0.22f), glm::vec3(0.30f, 0.20f, 0.14f), g_texNoise);

    float flap = sinf(t * 5.2f) * 0.55f; // Smooth wing-flap animation.
    for (int s = -1; s <= 1; s += 2) {
        // Draw the upper wing as a violet flattened sphere with white spots
        glm::mat4 baseU = root * Tm(s * 0.10f, 0.12f, 0) * Rym(-s * flap) * Tm(s * 0.82f, 0, 0) * Rzm(-s * PI * 0.5f + s * 0.30f);
        drawLit(g_sphere, baseU * Sm(0.48f, 0.75f, 0.05f), glm::vec3(0.62f, 0.38f, 0.88f), g_texNoise, 0.5f);
        drawLit(g_sphere, baseU * Tm(0.10f, 0.32f, 0.06f) * Sm(0.09f, 0.13f, 0.025f), glm::vec3(0.98f), g_texNoise, 0.4f); // Wing spot.
        drawLit(g_sphere, baseU * Tm(-0.14f, 0.02f, 0.06f) * Sm(0.06f, 0.09f, 0.025f), glm::vec3(0.98f), g_texNoise, 0.4f); // Wing spot.
        // Draw the lower wing as a rounded orange flattened sphere with one spot
        glm::mat4 baseL = root * Tm(s * 0.10f, -0.38f, 0) * Rym(-s * flap * 0.9f) * Tm(s * 0.62f, 0, 0) * Rzm(-s * PI * 0.5f - s * 0.35f);
        drawLit(g_sphere, baseL * Sm(0.40f, 0.53f, 0.045f), glm::vec3(0.96f, 0.55f, 0.24f), g_texNoise, 0.5f);
        drawLit(g_sphere, baseL * Tm(0.0f, 0.18f, 0.05f) * Sm(0.07f, 0.10f, 0.025f), glm::vec3(0.98f), g_texNoise, 0.4f); // Wing spot.
        // Draw each antenna as a thin cube with a small spherical tip
        glm::mat4 ant = root * Tm(0, 1.05f, 0) * Rzm(-s * 0.5f);
        drawLit(g_cube, ant * Tm(0, 0.28f, 0) * Sm(0.05f, 0.55f, 0.05f), glm::vec3(0.25f, 0.18f, 0.12f), g_texNoise);
        drawLit(g_sphere, ant * Tm(0, 0.62f, 0) * Sm(0.10f), glm::vec3(0.62f, 0.38f, 0.88f), g_texNoise);
    }
}

void drawAliveHeart(float t) {
    drawSceneGround();
    drawCelebrationParticles(t);
    drawBlobShadow(0, 0, 1.0f, 0.5f);

    float appear = smoothstepf(g_celebrateTime / 1.2f);
    float beat = 1.0f + 0.10f * powf(fabsf(sinf(t * 3.0f)), 6.0f);
    glm::mat4 root = Tm(0, 0.8f, 0) * Rym(sinf(t * 0.8f) * 0.4f) * Sm(appear * beat);
    for (int r = 1; r <= 5; ++r) {
        for (int i = 0; i < 48; ++i) {
            glm::vec2 p = heartPt(2.0f * PI * i / 48.0f) * (0.09f * r / 5.0f);
            drawLit(g_sphere, root * Tm(p.x, p.y, 0) * Sm(0.2f), glm::vec3(0.92f, 0.08f, 0.22f), g_texNoise, 0.5f);
        }
    }
}

void drawAliveBird(float t) {
    drawSceneGround();
    drawCelebrationParticles(t);

    float ft = t * 0.6f;
    glm::vec3 bp(cosf(ft) * 2.2f, 0.8f + sinf(t * 2.0f) * 0.15f, sinf(ft) * 1.0f);
    float heading = atan2f(-cosf(ft) * 1.0f, -sinf(ft) * 2.2f);
    drawBlobShadow(bp.x, bp.z, 0.7f, 0.4f);

    glm::mat4 bird = Tm3(bp) * Rym(heading) * Sm(smoothstepf(g_celebrateTime / 1.2f));
    glm::vec3 blue(0.10f, 0.45f, 0.90f), dark(0.06f, 0.22f, 0.60f);
    drawLit(g_sphere, bird * Sm(0.75f, 0.42f, 0.38f), blue, g_texNoise, 0.5f);                  // Body.
    drawLit(g_sphere, bird * Tm(0.70f, 0.35f, 0) * Sm(0.32f), blue, g_texNoise, 0.5f);          // Head.
    drawLit(g_pyramid, bird * Tm(1.12f, 0.33f, 0) * Rzm(-PI * 0.5f) * Sm(0.20f, 0.34f, 0.20f),
            glm::vec3(1.0f, 0.65f, 0.05f), g_texNoise, 0.5f);                                   // Beak.
    drawLit(g_pyramid, bird * Tm(-0.95f, 0.08f, 0) * Rzm(-PI * 0.5f) * Sm(0.50f, 0.70f, 0.12f),
            dark, g_texNoise, 0.4f);                                                            // Tail.
    float flap = sinf(t * 8.0f) * 0.7f;
    for (int s = -1; s <= 1; s += 2) {
        drawLit(g_sphere, bird * Tm(0, 0.10f, s * 0.25f) * Rxm(-s * flap) * Tm(0, 0, s * 0.60f) * Sm(0.40f, 0.06f, 0.70f),
                dark, g_texNoise, 0.5f);                                                        // Wing.
        drawLit(g_sphere, bird * Tm(0.82f, 0.43f, s * 0.27f) * Sm(0.07f), glm::vec3(0.05f), g_texNoise, 0.8f); // Eye.
    }
}

// ===== kit_corner.cpp ====================================================
/*
 * STITCH IT ALIVE!
 * The animated three-dimensional sewing-kit corner on the menu.
 */


void renderKitCorner(float t) {
    int size = min(300, min(g_fbW / 4, g_fbH / 3));
    if (size < 90) return;
    // Position the sewing-kit viewport inside the gold border with consistent margins
    int mx = (int)(g_fbW * 0.055f);
    int my = (int)(g_fbH * 0.09f);
    int vx = g_fbW - size - mx;
    int vy = g_fbH - size - my;

    glViewport(g_vpX + vx, g_vpY + vy, size, size);
    glEnable(GL_SCISSOR_TEST);
    glScissor(g_vpX + vx, g_vpY + vy, size, size);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glClearColor(0.10f, 0.10f, 0.18f, 1.0f); // Deep indigo background color.
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);

    g_proj = glm::perspective(glm::radians(45.0f), 1.0f, 0.1f, 50.0f);
    g_camPos = glm::vec3(2.3f, 1.8f, 3.3f);
    g_view = glm::lookAt(g_camPos, glm::vec3(0, 0.05f, 0), glm::vec3(0, 1, 0));

    drawLit(g_plane, Tm(0, -0.55f, 0) * Rxm(-PI * 0.5f) * Sm(3.4f, 3.4f, 1),
            glm::vec3(1.0f), g_texCloth, 0.05f);
    // Draw the thread box as a slowly rotating cube
    drawLit(g_cube, Tm(-0.62f, 0.02f, 0) * Rym(t * 0.7f) * Rxm(0.35f) * Sm(0.85f),
            glm::vec3(0.85f, 0.42f, 0.40f), g_texCloth, 0.3f);
    // Draw the yarn ball as a sphere
    drawLit(g_sphere, Tm(0.66f, 0.02f, 0.12f) * Sm(0.52f), glm::vec3(0.85f, 0.30f, 0.28f), g_texNoise, 0.4f);
    // Draw a small gold pyramid as a decorative button container
    drawLit(g_pyramid, Tm(0.02f, -0.34f, 0.62f) * Rym(-t * 0.5f) * Sm(0.55f, 0.42f, 0.55f),
            glm::vec3(0.95f, 0.72f, 0.30f), g_texNoise, 0.7f);

    // Draw the corner frame and restore the full-screen 2D viewport
    setViewport();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    float x0 = (vx / (float)g_fbW) * WORLD_W - WORLD_W * 0.5f;
    float x1 = ((vx + size) / (float)g_fbW) * WORLD_W - WORLD_W * 0.5f;
    float yMin = WORLD_H * 0.5f - ((float)(g_fbH - vy) / (float)g_fbH) * WORLD_H;
    float yMax = WORLD_H * 0.5f - ((float)(g_fbH - (vy + size)) / (float)g_fbH) * WORLD_H;
    bRectOutline({x0, yMin}, {x1, yMax}, 0.05f, col(PAL_GOLD));
    flushBatch(ortho2D(), false, 0);
}

// ===== menus.cpp =========================================================
/*
 * STITCH IT ALIVE!
 * Menu, help, decoration, and game-over screens.
 */


void drawMenuDeco() {
    // Draw a large stitched flower in the lower-left corner
    glm::vec2 headC(-4.95f, -2.05f);
    vector<glm::vec2> stem = quadBezier({-5.5f, -3.3f}, {-5.35f, -2.85f}, {-4.95f, -2.5f}, 12);
    for (size_t i = 1; i < stem.size(); ++i)
        bLine(stem[i - 1], stem[i], 0.09f, col(52, 140, 70));
    bEllipse({-4.55f, -2.55f}, 0.42f, 0.19f, -0.6f, col(52, 140, 70), 20);   // Leaf.
    for (int k = 0; k < 8; ++k) {
        float a = k * PI * 0.25f;
        glm::vec2 pc = headC + glm::vec2(cosf(a), sinf(a)) * 0.52f;
        glm::vec4 petal = (k % 2 == 0) ? col(224, 92, 122) : col(240, 130, 145);
        bEllipse(pc, 0.52f, 0.27f, a, petal, 22);
    }
    bDisc(headC, 0.34f, col(243, 188, 62), 26);
    bDisc(headC, 0.20f, col(232, 140, 40), 22);

    // Draw the yarn ball in the lower-right corner with wrapped bands and a loose thread
    glm::vec2 yarnC(4.55f, -2.05f);
    bDisc(yarnC, 0.92f, col(196, 58, 52), 34);
    bEllipseRing(yarnC, 0.92f, 0.36f, 0.0f, 0.07f, col(150, 36, 42), 36);
    bEllipseRing(yarnC, 0.92f, 0.36f, 1.05f, 0.07f, col(150, 36, 42), 36);
    bEllipseRing(yarnC, 0.92f, 0.36f, -1.05f, 0.07f, col(150, 36, 42), 36);
    bEllipseRing(yarnC, 0.92f, 0.36f, 0.52f, 0.07f, col(170, 44, 48), 36);
    for (int i = 0; i < 16; ++i) {
        float x0 = 3.3f + i * 0.15f;
        float y0 = -2.85f + 0.16f * sinf(i * 0.9f);
        float x1 = x0 + 0.15f;
        float y1 = -2.85f + 0.16f * sinf((i + 1) * 0.9f);
        bLine({x0, y0}, {x1, y1}, 0.06f, col(0, 145, 135));
    }
    flushBatch(ortho2D(), false, 0);
}

void drawMenu() {
    drawFabricBase(false);
    drawMenuDeco();

    glm::vec4 maroon = col(PAL_CRIMSON);
    glm::vec4 teal = col(PAL_TEAL);
    glm::vec4 dark = col(74, 42, 32);

    drawText("STITCH IT ALIVE!", -5.55f, 2.82f, fitScale("STITCH IT ALIVE!", 0.135f, 8.25f), maroon);
    drawText("THE ULTIMATE KANTHA CHAMPIONSHIP", -5.55f, 1.95f, 0.055f, teal);

    const char* items[][2] = {
        {"ENTER", "START 2-PLAYER CHAMPIONSHIP"},
        {"H", "HELP AND CONTROLS"},
        {"ESC", "EXIT"},
    };
    float y = 1.42f;
    for (const auto& it : items) {
        drawPanel(-5.6f, y - 0.42f, 3.2f, y + 0.08f, col(PAL_GOLD));
        drawText(it[0], -5.4f, y - 0.07f, 0.052f, col(PAL_GOLD));
        drawText(it[1], -3.75f, y - 0.07f, 0.052f, col(PAL_CREAM));
        y -= 0.62f;
    }
    drawText("SINGLE PLAYER PRACTICE - PRESS 1 TO 5", -3.95f, y - 0.02f, 0.038f, maroon);
    char buf[96];
    string names;
    for (int i = 0; i < (int)g_levels.size(); ++i) {
        snprintf(buf, sizeof(buf), "%d %s   ", i + 1, g_levels[(size_t)i].title.c_str());
        names += buf;
    }
    drawText(names, -3.95f, y - 0.45f, fitScale(names, 0.042f, 7.3f), dark);
    flushBatch(ortho2D(), false, 0);

    renderKitCorner(g_tNow);
}

void drawHelp() {
    drawFabricBase();
    glm::vec4 maroon = col(PAL_CRIMSON);
    glm::vec4 teal = col(PAL_TEAL);
    glm::vec4 dark = col(74, 42, 32);

    bRectC({0, 0}, {4.9f, 2.7f}, glm::vec4(0.97f, 0.92f, 0.79f, 0.96f));
    bRectOutline({-4.9f, -2.7f}, {4.9f, 2.7f}, 0.06f, maroon);
    bRectOutline({-4.68f, -2.48f}, {4.68f, 2.48f}, 0.03f, col(PAL_GOLD));

    drawTextCentered("HELP AND CONTROLS", 0.0f, 2.30f, 0.090f, maroon);

    const char* rows[][3] = {
        {"", "PLAYER 1", "PLAYER 2"},
        {"MOVE NEEDLE", "MOUSE", "MOUSE"},
        {"UNDO STITCH", "Q", "BACKSPACE"},
        {"START TURN", "CLICK", "CLICK"},
    };
    float y = 1.62f;
    for (const auto& r : rows) {
        drawText(r[0], -4.35f, y, 0.046f, dark);
        drawText(r[1], -1.0f, y, 0.046f, teal);
        drawText(r[2], 2.0f, y, 0.046f, maroon);
        y -= 0.34f;
    }
    const char* lines[] = {
        "BOTH PLAYERS STITCH THE SAME DESIGN WITH THE SAME TIME AND 3 LIVES.",
        "STAY ON THE DASHED LINE. TOO FAR FOR TOO LONG BREAKS THE THREAD.",
        "GOLDEN SPOOL +250. ACCURACY, COMBOS AND FINISHING SCORE MORE.",
        "THREAD BREAK -250. ONLY THE WINNER'S STITCHES COME ALIVE.",
        "V: 2D/3D VIEW   1 2 3: LIGHTING   ESC: PAUSE OR MENU",
        "KEYS ALSO WORK: P1 WASD + Q + SPACE, P2 ARROWS + BACKSPACE + ENTER.",
        "PRACTICE MODE: MOVE THE MOUSE TO MOVE THE NEEDLE. KEYS ALSO WORK.",
    };
    y -= 0.08f;
    for (const char* ln : lines) {
        drawText(ln, -4.35f, y, fitScale(ln, 0.040f, 8.7f), dark);
        y -= 0.33f;
    }

    float blink = 0.72f + 0.28f * sinf(g_tNow * 4.0f);
    drawTextCentered("ESC - BACK", 0.0f, -2.30f, 0.05f, glm::vec4(maroon.r, maroon.g, maroon.b, blink));
    flushBatch(ortho2D(), false, 0);
}

void drawGameOver() {
    drawFabricBase();
    drawPathAndNeedle();

    glm::vec4 maroon = col(PAL_CRIMSON);
    glm::vec4 dark = col(74, 42, 32);
    char buf[96];

    bRectC({0, 0.15f}, {3.1f, 1.55f}, glm::vec4(0.97f, 0.92f, 0.79f, 0.96f));
    bRectOutline({-3.1f, -1.4f}, {3.1f, 1.7f}, 0.06f, maroon);

    drawTextCentered("THREAD BROKE!", 0.0f, 1.30f, 0.095f, col(205, 40, 35));
    snprintf(buf, sizeof(buf), "LEVEL %d - %s", g_levelIndex + 1, g_levels[(size_t)g_levelIndex].title.c_str());
    drawTextCentered(buf, 0.0f, 0.68f, 0.055f, dark);

    int total = (int)g_levels[(size_t)g_levelIndex].path.size();
    snprintf(buf, sizeof(buf), "STITCHED %d%%", (int)(100.0f * (g_progress - 1) / max(1, total - 1)));
    drawTextCentered(buf, 0.0f, 0.22f, 0.055f, dark);

    float blink = 0.72f + 0.28f * sinf(g_tNow * 4.0f);
    drawTextCentered("ENTER - TRY AGAIN", 0.0f, -0.42f, 0.055f, glm::vec4(maroon.r, maroon.g, maroon.b, blink));
    drawTextCentered("ESC - MENU", 0.0f, -0.92f, 0.045f, dark);
    flushBatch(ortho2D(), false, 0);
}

// ===== celebration_screen.cpp ============================================
/*
 * STITCH IT ALIVE!
 * Celebration background, scene selection, and result overlay.
 */


void drawCelebrateOverlay() {
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    const char* aliveText = (L.alive == ALIVE_FLOWER) ? "THE FLOWER IS ALIVE!"
                        : (L.alive == ALIVE_FISH) ? "THE FISH IS ALIVE!"
                        : (L.alive == ALIVE_HEART) ? "THE HEART IS ALIVE!"
                        : (L.alive == ALIVE_BIRD) ? "THE BIRD IS ALIVE!"
                        : (L.alive == ALIVE_KANTHA) ? "THE KANTHA IS ALIVE!" : "THE BUTTERFLY IS ALIVE!";
    bool last = (g_levelIndex + 1 >= (int)g_levels.size());

    setViewport();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (g_champ.active) { drawWinnerOverlay(); return; }

    bRectC({0, 2.82f}, {3.6f, 0.78f}, glm::vec4(0.14f, 0.09f, 0.08f, 0.92f));
    bRectOutline({-3.6f, 2.04f}, {3.6f, 3.60f}, 0.045f, col(PAL_GOLD));
    drawTextCentered(aliveText, 0.0f, 3.43f, 0.052f, col(250, 240, 214));

    char buf[96];
    snprintf(buf, sizeof(buf), "TIME %ds - STITCHES %d - SCORE %d", (int)g_levelTime, (int)L.path.size() - 1, g_score);
    drawTextCentered(buf, 0.0f, 3.08f, fitScale(buf, 0.036f, 6.8f), col(232, 200, 140));
    float blink = 0.72f + 0.28f * sinf(g_tNow * 4.0f);
    const char* hint = last ? "ENTER - BACK TO MENU" : "ENTER - NEXT LEVEL";
    bRectC({0, -3.08f}, {2.65f, 0.38f}, glm::vec4(0.14f, 0.09f, 0.08f, 0.72f));
    drawTextCentered(hint, 0.0f, -2.90f, 0.046f, glm::vec4(0.98f, 0.94f, 0.84f, blink));
    flushBatch(ortho2D(), false, 0);
    drawFadeOverlay(); // Fade in when the celebration begins.
}

void renderCelebrate() {
    setViewport();
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glClearColor(1.00f, 0.85f, 0.30f, 1.0f); // Warm yellow background color.
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Draw a sunset sky gradient using corner colors blended by OpenGL
    glDisable(GL_DEPTH_TEST);
    glm::vec4 low = col(255, 170, 110), high = col(255, 232, 140);
    bVert({-6.4f, -3.6f}, low, {0, 0}); bVert({6.4f, -3.6f}, low, {0, 0}); bVert({6.4f, 3.6f}, high, {0, 0});
    bVert({-6.4f, -3.6f}, low, {0, 0}); bVert({6.4f, 3.6f}, high, {0, 0}); bVert({-6.4f, 3.6f}, high, {0, 0});
    flushBatch(ortho2D(), false, 0);
    glEnable(GL_DEPTH_TEST);

    float aspect = (float)g_fbW / (float)max(1, g_fbH);
    g_proj = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 60.0f);
    g_camPos = glm::vec3(sinf(g_tNow * 0.22f) * 0.7f, 1.75f, 7.6f);
    g_view = glm::lookAt(g_camPos, glm::vec3(0, 0.55f, 0), glm::vec3(0, 1, 0));

    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    if (L.alive == ALIVE_FLOWER) drawAliveFlower(g_tNow);
    else if (L.alive == ALIVE_FISH) drawAliveFish(g_tNow);
    else if (L.alive == ALIVE_HEART) drawAliveHeart(g_tNow);
    else if (L.alive == ALIVE_BIRD) drawAliveBird(g_tNow);
    else if (L.alive == ALIVE_KANTHA) drawAliveKantha(g_tNow);
    else drawAliveButterfly(g_tNow);

    drawCelebrateOverlay();
}

// ===== frame.cpp =========================================================
/*
 * STITCH IT ALIVE!
 * Frame transitions and top-level screen rendering.
 */


void drawFadeOverlay() {
    float fadeTime = (g_screen == CELEBRATE) ? 0.55f : 0.45f;
    float a = 1.0f - smoothstepf(g_screenTime / fadeTime);
    if (a <= 0.001f) return;
    if (a > 1.0f) a = 1.0f;
    bRectC({0.0f, 0.0f}, {6.4f, 3.6f}, glm::vec4(0.05f, 0.03f, 0.06f, a));
    flushBatch(ortho2D(), false, 0);
}

void renderFrame() {
    if (g_screen == CELEBRATE) {
        renderCelebrate();
        return;
    }

    setViewport();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // Letterbox background color.
    glClear(GL_COLOR_BUFFER_BIT);

    switch (g_screen) {
    case MENU: drawMenu(); break;
    case HELP: drawHelp(); break;
    case PLAY:
        drawFabricBase();
        drawPathAndNeedle();
        drawHUD();
        if (g_champ.active) drawChampionshipHUD();
        break;
    case TURN_INTRO: drawTurnIntro(); break;
    case LEVEL_RESULT: drawLevelResult(); break;
    case FINAL_RESULT: drawFinalResult(); break;
    case GAMEOVER: drawGameOver(); break;
    default: break;
    }
    drawFadeOverlay(); // Draw the screen-transition fade overlay on top.
    glDisable(GL_BLEND);
}

// ===== champion_levels.cpp ===============================================
/*
 * STITCH IT ALIVE!
 * The five championship designs. Each one is a single connected stitching line,
 * and each level has more turns and inner detail than the one before.
 * The original practice designs remain in levels.cpp.
 */


namespace {

const float STEP = 0.16f; // Distance between stitch points.

// Pen that continues the current line with evenly spaced points.
struct Pen {
    vector<glm::vec2> p;
    explicit Pen(float x, float y) { p.push_back({x, y}); }
    void add(const vector<glm::vec2>& curve) {
        for (const glm::vec2& v : curve) {
            float d = glm::length(v - p.back());
            if (d < STEP) continue;
            int n = (int)ceilf(d / (STEP * 1.25f));
            glm::vec2 from = p.back();
            for (int k = 1; k <= n; ++k) p.push_back(glm::mix(from, v, k / (float)n));
        }
    }
    void line(float x, float y) { add({{x, y}}); }
    void curve(float cx, float cy, float x, float y) { add(quadBezier(p.back(), {cx, cy}, {x, y}, 80)); }
    // Full or partial ellipse, starting at angle a0.
    void oval(float cx, float cy, float rx, float ry, float a0, float sweep) {
        vector<glm::vec2> v;
        for (int i = 0; i <= 160; ++i) {
            float a = a0 + sweep * i / 160.0f;
            v.push_back({cx + rx * cosf(a), cy + ry * sinf(a)});
        }
        add(v);
    }
};

// Flower head: six scalloped petals around a round centre.
void flowerHead(Pen& pen, float cx, float cy, float r) {
    vector<glm::vec2> v;
    for (int i = 0; i <= 240; ++i) {
        float a = -PI * 0.5f + 2.0f * PI * i / 240.0f;
        float k = r * (0.68f + 0.32f * fabsf(sinf(3.0f * (a + PI * 0.5f))));
        v.push_back({cx + k * cosf(a), cy + k * sinf(a)});
    }
    pen.add(v);
    pen.line(cx, cy - r * 0.36f);
    pen.oval(cx, cy, r * 0.36f, r * 0.36f, -PI * 0.5f, 2.0f * PI);
}

LevelDef make(const char* title, Rgb thread, AliveType alive, const char* hint,
              const Pen& pen, glm::vec2 s0, glm::vec2 s1, glm::vec2 s2) {
    LevelDef L;
    L.title = title;
    L.thread = thread;
    L.alive = alive;
    L.hint = hint;
    L.path = pen.p;
    L.spools = {s0, s1, s2};
    return L;
}

// Spool beside the path, a little off the line, at a fraction of its length.
glm::vec2 beside(const Pen& pen, float fraction) {
    size_t i = (size_t)(fraction * (pen.p.size() - 2));
    glm::vec2 d = glm::normalize(pen.p[i + 1] - pen.p[i]);
    glm::vec2 s = pen.p[i] + glm::vec2(-d.y, d.x) * 0.48f;
    return {clampf(s.x, -5.4f, 5.4f), clampf(s.y, -2.6f, 2.35f)};
}

LevelDef finish(const char* title, Rgb thread, AliveType alive, const char* hint, const Pen& pen) {
    return make(title, thread, alive, hint, pen, beside(pen, 0.18f), beside(pen, 0.52f), beside(pen, 0.83f));
}

} // namespace

float defaultTimeLimit(int level) {
    // Seconds per turn. Change these values to tune the championship.
    static const float LIMIT[5] = {45.0f, 55.0f, 70.0f, 75.0f, 110.0f};
    return LIMIT[max(0, min(level, 4))];
}

vector<LevelDef> buildChampionshipLevels() {
    vector<LevelDef> levels;

    { // 1. Flower: stem, two leaves, petals, and centre.
        Pen p(-2.6f, -2.3f);
        p.curve(-1.9f, -1.9f, -1.2f, -1.65f);
        p.curve(-2.6f, -1.6f, -2.5f, -0.6f);
        p.curve(-1.3f, -0.7f, -1.2f, -1.65f);
        p.curve(-0.3f, -1.4f, 0.0f, -0.95f);
        p.curve(0.5f, -1.9f, 1.8f, -1.8f);
        p.curve(1.3f, -0.7f, 0.0f, -0.95f);
        p.line(0.0f, -0.48f);
        flowerHead(p, 0.0f, 0.75f, 1.55f);
        levels.push_back(finish("FLOWER", {198, 45, 40}, ALIVE_FLOWER,
                                "STEM, TWO LEAVES, PETALS, THEN THE CENTRE.", p));
    }
    { // 2. Fish: body, fins, tail, eye, gill, and scale rows.
        Pen p(3.4f, 0.0f);
        p.curve(2.5f, 1.3f, 0.9f, 1.4f);
        p.curve(0.2f, 2.5f, -0.9f, 1.25f);
        p.curve(-1.8f, 0.9f, -2.3f, 0.3f);
        p.curve(-3.1f, 0.8f, -4.4f, 1.6f);
        p.curve(-3.4f, 0.0f, -4.4f, -1.6f);
        p.curve(-3.1f, -0.8f, -2.3f, -0.3f);
        p.curve(-1.6f, -1.1f, -0.7f, -1.3f);
        p.curve(-0.2f, -2.4f, 0.9f, -1.35f);
        p.curve(2.5f, -1.2f, 3.4f, 0.0f);
        p.line(2.75f, 0.3f);
        p.oval(2.45f, 0.3f, 0.3f, 0.3f, 0.0f, 2.0f * PI);
        p.line(1.8f, 0.9f);
        p.curve(1.0f, 0.0f, 1.8f, -0.9f);
        p.curve(0.7f, -1.0f, 0.7f, -0.45f);
        p.curve(1.5f, -0.1f, 0.6f, 0.35f);
        p.curve(1.3f, 0.8f, 0.1f, 0.8f);
        p.curve(-0.8f, 0.4f, 0.0f, 0.0f);
        p.curve(-0.9f, -0.4f, -0.1f, -0.8f);
        p.curve(-1.6f, -0.6f, -2.0f, 0.0f);
        levels.push_back(finish("FISH", {0, 120, 140}, ALIVE_FISH,
                                "BODY, FINS AND TAIL, THEN EYE, GILL AND SCALES.", p));
    }
    { // 3. Butterfly: four wings, each with an inner motif, and antennae.
        Pen p(0.0f, 0.2f);
        for (int s = 1; s >= -1; s -= 2) {
            float x = (float)s;
            p.curve(1.0f * x, 3.0f, 3.6f * x, 2.2f);   // Upper wing.
            p.curve(4.6f * x, 0.3f, 2.2f * x, 0.1f);
            p.oval(2.2f * x, 1.05f, 0.85f * x, 0.6f, -PI * 0.5f, 2.0f * PI);
            p.line(0.0f, 0.0f);
            p.curve(2.6f * x, -0.1f, 2.9f * x, -1.3f); // Lower wing.
            p.curve(2.5f * x, -3.0f, 1.0f * x, -2.1f);
            p.oval(1.55f * x, -1.35f, 0.55f, 0.5f, s > 0 ? -PI * 0.7f : -PI * 0.3f, 2.0f * PI * x);
            p.line(0.0f, -0.4f);
            p.line(0.0f, 0.2f);
        }
        p.line(0.0f, 0.9f);
        p.curve(-0.2f, 1.9f, -0.9f, 2.3f);
        p.curve(-0.2f, 1.9f, 0.0f, 0.9f);
        p.curve(0.2f, 1.9f, 0.9f, 2.3f);
        levels.push_back(finish("BUTTERFLY", {150, 40, 140}, ALIVE_BUTTERFLY,
                                "FOUR WINGS, THEIR INNER RINGS, THEN THE ANTENNAE.", p));
    }
    { // 4. Bird: head, crest, beak, body, scalloped wing, and tail feathers.
        Pen p(-2.0f, -0.1f);
        p.curve(-0.8f, 1.0f, 0.9f, 0.7f);
        p.curve(1.1f, 2.0f, 2.2f, 1.9f);
        p.curve(1.8f, 2.4f, 1.6f, 2.35f);   // Crest.
        p.curve(2.3f, 2.4f, 2.5f, 1.85f);
        p.curve(3.1f, 1.7f, 3.0f, 1.35f);
        p.line(4.2f, 1.05f);                // Beak.
        p.line(3.0f, 0.75f);
        p.curve(3.1f, -1.0f, 1.4f, -1.7f);
        p.curve(-0.6f, -2.2f, -2.0f, -0.9f);
        p.line(-2.0f, -0.1f);
        p.curve(0.0f, 0.7f, 2.0f, -0.1f);   // Wing with feather scallops.
        p.curve(1.9f, -1.0f, 1.1f, -0.8f);
        p.curve(0.8f, -1.6f, 0.2f, -0.9f);
        p.curve(-0.3f, -1.6f, -0.8f, -0.8f);
        p.curve(-1.4f, -1.2f, -2.0f, -0.1f);
        p.curve(-3.0f, 0.8f, -4.6f, 1.5f);  // Three tail feathers.
        p.curve(-3.9f, 0.3f, -2.2f, -0.35f);
        p.curve(-3.4f, 0.0f, -4.9f, -0.2f);
        p.curve(-3.7f, -0.9f, -2.2f, -0.65f);
        p.curve(-3.4f, -1.2f, -4.3f, -2.1f);
        p.curve(-2.6f, -2.0f, -1.9f, -0.9f);
        p.line(-1.0f, -0.1f);
        p.curve(0.0f, 0.2f, 0.9f, -0.3f);
        p.line(2.3f, 1.25f);
        p.oval(2.3f, 1.4f, 0.17f, 0.17f, -PI * 0.5f, 2.0f * PI); // Eye.
        levels.push_back(finish("BIRD", {30, 90, 190}, ALIVE_BIRD,
                                "HEAD AND BODY, WING FEATHERS, THEN THE TAIL.", p));
    }
    { // 5. Nakshi Kantha: border, flower, leaves, heart, fish, and bird.
        Pen p(-5.3f, -2.25f);
        for (int i = 0; i < 9; ++i) { // Scalloped bottom border.
            float x = -5.3f + i * 10.6f / 9.0f;
            p.curve(x + 0.59f, -1.6f, x + 10.6f / 9.0f, -2.25f);
        }
        p.curve(5.5f, -1.2f, 4.6f, -0.9f);
        p.curve(3.8f, 0.1f, 2.6f, -0.6f);    // Fish.
        p.line(1.8f, 0.0f);
        p.line(1.8f, -1.2f);
        p.line(2.6f, -0.6f);
        p.curve(3.8f, -1.5f, 4.6f, -0.9f);
        p.curve(5.6f, 0.2f, 4.7f, 0.9f);     // Bird.
        p.line(5.4f, 1.3f);
        p.curve(4.7f, 2.3f, 3.9f, 1.6f);
        p.curve(2.9f, 2.4f, 1.9f, 2.0f);
        p.curve(2.5f, 0.7f, 4.7f, 0.9f);
        p.curve(3.5f, 1.9f, 2.8f, 1.4f);
        p.curve(2.0f, 0.5f, 0.0f, -0.9f);
        vector<glm::vec2> heart;             // Heart.
        for (int i = 0; i <= 120; ++i)
            heart.push_back(heartPt(PI + 2.0f * PI * i / 120.0f) * 0.11f + glm::vec2(0.0f, 0.97f));
        p.add(heart);
        p.curve(-0.6f, -1.7f, -1.7f, -1.1f); // Leaf.
        p.curve(-1.0f, -0.3f, 0.0f, -0.9f);
        p.curve(-1.5f, -1.6f, -3.3f, -1.0f);
        p.line(-3.3f, -0.73f);
        flowerHead(p, -3.3f, 0.55f, 1.55f);
        p.line(-3.3f, 1.45f);
        p.curve(-2.6f, 2.6f, -1.2f, 2.0f);   // Vine with a second leaf.
        p.curve(-1.6f, 1.3f, -2.3f, 2.2f);
        p.curve(-3.8f, 2.7f, -5.2f, 2.1f);
        levels.push_back(finish("NAKSHI KANTHA", {150, 35, 60}, ALIVE_KANTHA,
                                "BORDER, FISH, BIRD, HEART, LEAF AND FLOWER.", p));
    }
    return levels;
}

// ===== championship.cpp ==================================================
/*
 * STITCH IT ALIVE!
 * Two-player championship rules: turns, measurement, scoring, and winners.
 * This file has no drawing code, so it can be tested without a window.
 */


namespace {
vector<LevelDef> practiceLevels; // Saved while the championship designs are loaded.

void showTurnIntro() {
    loadLevel(g_levelIndex);     // Fresh board, lives, spools, and undo history.
    g_board3D = true;
    g_screen = TURN_INTRO;
    g_screenTime = 0.0f;
}

void showPractice() {
    g_champ.active = false;
    g_levels = practiceLevels;
    loadLevel(0);
    g_screen = MENU;
}
} // namespace

void startChampionship() {
    if (!g_champ.active) practiceLevels = g_levels; // Never save the match set as practice.
    g_levels = buildChampionshipLevels();
    g_champ = Championship();
    g_champ.active = true;
    g_levelIndex = 0;
    g_champ.timeLimit = defaultTimeLimit(0);
    showTurnIntro();
}

void leaveChampionship() { showPractice(); }

void beginTurn() {
    loadLevel(g_levelIndex);
    g_champ.paused = false;
    g_champ.started = false;
    g_champ.accSum = g_champ.accTime = 0.0f;
    g_champ.lastProgress = 1;
    g_champ.stitchAccuracy.clear();
    g_champ.quitAsked = -10.0f;
    g_ambientOn = g_diffuseOn = g_specularOn = true; // Same view for both players.
    g_champ.bestCombo = 0;
    g_champ.turn[g_champ.player] = TurnStats();
    g_screen = PLAY;
}

// Final score = stitches and combos + spools + bonuses - thread breaks.
void scoreTurn(TurnStats& t, float timeLimit) {
    int stitched = max(0, t.progress - 1);
    t.completed = t.progress >= t.total;
    t.spoolBonus = 250 * t.spools;
    t.completionBonus = t.completed ? 1000 : 0;
    // Accuracy is worth up to 10 points for every stitch made.
    t.accuracyBonus = (int)lround(10.0f * stitched * clampf(t.accuracy, 0.0f, 1.0f));
    t.timeBonus = t.completed ? 10 * (int)max(0.0f, timeLimit - t.time) : 0;
    t.comboBonus = 5 * t.bestCombo;
    t.breakPenalty = 250 * t.breaks;
    t.finalScore = max(0, t.stitchPoints + t.spoolBonus + t.completionBonus + t.accuracyBonus +
                          t.timeBonus + t.comboBonus - t.breakPenalty);
}

void champTrack(float dt) {
    if (g_screen != PLAY) return;
    const vector<glm::vec2>& path = g_levels[(size_t)g_levelIndex].path;
    float speed = glm::length(g_needleVel);
    if (!g_champ.started) {
        if (speed < 0.05f) { g_levelTime = 0.0f; return; } // Clock waits for the first move.
        g_champ.started = true;
    }
    if (speed > 0.3f) { // Only a moving needle is judged, so waiting earns nothing.
        // Compare with the part of the line being stitched, not any line on the board.
        size_t lo = (size_t)max(1, g_progress - 6), hi = min(path.size() - 1, (size_t)g_progress + 5);
        float nearest = 1e9f;
        for (size_t i = lo; i <= hi; ++i) {
            glm::vec2 a = path[i - 1], ab = path[i] - a;
            float u = clampf(glm::dot(g_needlePos - a, ab) / max(1e-6f, glm::dot(ab, ab)), 0.0f, 1.0f);
            nearest = min(nearest, glm::length(g_needlePos - (a + ab * u)));
        }
        g_champ.accSum += dt * (1.0f - clampf((nearest - 0.06f) / 0.45f, 0.0f, 1.0f));
        g_champ.accTime += dt;
    }
    // Each new stitch keeps the accuracy of the movement that made it, so circling
    // over finished work cannot raise the result. Undo and redo replaces the value.
    if (g_progress > g_champ.lastProgress) {
        float made = g_champ.accTime > 0.0f ? g_champ.accSum / g_champ.accTime : 1.0f;
        g_champ.stitchAccuracy.resize((size_t)g_progress - 1, made);
        for (int i = g_champ.lastProgress; i < g_progress; ++i) g_champ.stitchAccuracy[(size_t)i - 1] = made;
        g_champ.accSum = g_champ.accTime = 0.0f;
        g_champ.lastProgress = g_progress;
    }
    g_champ.bestCombo = max(g_champ.bestCombo, g_combo);
    if (g_progress >= (int)path.size() || g_levelTime >= g_champ.timeLimit) champEndTurn();
}

float champAccuracy() {
    size_t n = min(g_champ.stitchAccuracy.size(), (size_t)max(0, g_progress - 1));
    float sum = 0.0f;
    for (size_t i = 0; i < n; ++i) sum += g_champ.stitchAccuracy[i];
    return n ? sum / (float)n : 0.0f;
}

void champEndTurn() {
    TurnStats& t = g_champ.turn[g_champ.player];
    t.total = (int)g_levels[(size_t)g_levelIndex].path.size();
    t.progress = g_progress;
    t.time = min(g_levelTime, g_champ.timeLimit);
    t.accuracy = champAccuracy();
    t.breaks = 3 - g_lives;
    t.bestCombo = max(g_champ.bestCombo, g_combo);
    t.spools = (int)g_spoolsGot[0] + (int)g_spoolsGot[1] + (int)g_spoolsGot[2];
    t.stitchPoints = g_score - 250 * t.spools;
    scoreTurn(t, g_champ.timeLimit);

    if (g_champ.player == 0) {
        g_champ.player = 1;
        showTurnIntro();
        return;
    }
    // Both turns are done: record the level result once.
    g_champ.total[0] += g_champ.turn[0].finalScore;
    g_champ.total[1] += g_champ.turn[1].finalScore;
    int w = levelWinner();
    if (w >= 0) ++g_champ.levelsWon[w];
    g_champ.history.push_back({g_champ.turn[0].finalScore, g_champ.turn[1].finalScore});
    g_screen = LEVEL_RESULT;
    g_screenTime = 0.0f;
}

int levelWinner() {
    int a = g_champ.turn[0].finalScore, b = g_champ.turn[1].finalScore;
    return a == b ? -1 : (a > b ? 0 : 1);
}

int overallWinner() {
    int a = g_champ.total[0], b = g_champ.total[1];
    return a == b ? -1 : (a > b ? 0 : 1);
}

void nextLevelOrFinal() {
    if (g_levelIndex + 1 >= (int)g_levels.size()) {
        g_screen = FINAL_RESULT;
        g_screenTime = 0.0f;
        return;
    }
    ++g_levelIndex;
    g_champ.player = 0;
    g_champ.turn[0] = g_champ.turn[1] = TurnStats();
    g_champ.timeLimit = defaultTimeLimit(g_levelIndex);
    showTurnIntro();
}

// Only a winner gets the living 3D artwork; a draw goes straight on.
void afterLevelResult() {
    if (levelWinner() < 0) { nextLevelOrFinal(); return; }
    g_celebrateTime = 0.0f;
    g_screenTime = 0.0f;
    g_screen = CELEBRATE;
}

namespace {
// Between turns, quitting needs a second ESC so results are not lost by accident.
void askToQuit() {
    if (g_tNow - g_champ.quitAsked < 3.0f) leaveChampionship();
    else g_champ.quitAsked = g_tNow;
}
} // namespace

void champKeys() {
    bool enter = keyPressed(GLFW_KEY_ENTER) || keyPressed(GLFW_KEY_KP_ENTER);
    bool space = keyPressed(GLFW_KEY_SPACE);
    bool esc = keyPressed(GLFW_KEY_ESCAPE);
    switch (g_screen) {
    case TURN_INTRO:
        if (esc) { askToQuit(); break; }
        if (g_champ.player == 0) { // The limit is chosen once and shared by both players.
            if (keyPressed(GLFW_KEY_LEFT_BRACKET)) g_champ.timeLimit = max(15.0f, g_champ.timeLimit - 5.0f);
            if (keyPressed(GLFW_KEY_RIGHT_BRACKET)) g_champ.timeLimit = min(240.0f, g_champ.timeLimit + 5.0f);
        }
        if (g_screenTime > 0.6f && (mouseClicked() || (g_champ.player == 0 ? space : enter))) beginTurn();
        break;
    case PLAY:
        if (g_champ.paused) {
            if (esc) leaveChampionship();
            else if (enter || space || mouseClicked()) { g_champ.paused = false; releaseMouse(); }
        } else if (esc) {
            g_champ.paused = true;
        } else if (keyPressed(g_champ.player == 0 ? GLFW_KEY_Q : GLFW_KEY_BACKSPACE)) {
            undoStitch(); // No restart in a championship: lives cannot be reset.
            g_champ.lastProgress = g_progress;
            g_champ.accSum = g_champ.accTime = 0.0f;
        }
        break;
    case LEVEL_RESULT:
        if (esc) askToQuit();
        else if ((enter || mouseClicked()) && g_screenTime > 1.0f) afterLevelResult();
        break;
    case CELEBRATE:
        if (esc) askToQuit();
        else if ((enter || mouseClicked()) && g_celebrateTime > 1.5f) nextLevelOrFinal();
        break;
    case FINAL_RESULT:
        if (esc || ((enter || mouseClicked()) && g_screenTime > 1.0f)) leaveChampionship();
        break;
    default:
        break;
    }
}

// ===== championship_ui.cpp ===============================================
/*
 * STITCH IT ALIVE!
 * Championship screens: turn guide, HUD, results, winner banner, and champion.
 */


namespace {
const glm::vec4 PANEL(0.14f, 0.08f, 0.08f, 0.93f);

glm::vec4 playerColour(int p) { return p == 0 ? col(80, 215, 205) : col(255, 145, 160); }

// The stitched (not living) artwork, translated and scaled into a frame.
void stitchedArt(int progress, glm::vec2 centre, float scale) {
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    glm::vec2 half(6.0f * scale, 2.85f * scale);
    bRectC(centre, half, col(PAL_CREAM));
    bRectOutline(centre - half, centre + half, 0.035f, col(PAL_GOLD));
    for (int i = 1; i < (int)L.path.size(); ++i) {
        glm::vec2 a = centre + L.path[(size_t)i - 1] * scale, b = centre + L.path[(size_t)i] * scale;
        bool done = i < progress;
        if (done || i % 2 == 0)
            bLine(a, b, done ? 0.045f : 0.028f, done ? col(L.thread) : col(150, 105, 90));
    }
}

void footer(const char* text) {
    if (g_tNow - g_champ.quitAsked < 3.0f) text = "PRESS ESC AGAIN TO QUIT THE MATCH";
    float blink = 0.75f + 0.25f * sinf(g_tNow * 4.0f);
    drawPanel(-4.2f, -3.32f, 4.2f, -2.84f, col(PAL_GOLD));
    drawTextCentered(text, 0.0f, -2.97f, fitScale(text, 0.047f, 8.0f), glm::vec4(1.0f, 0.95f, 0.82f, blink));
}
} // namespace

void drawPanel(float x0, float y0, float x1, float y1, const glm::vec4& border) {
    bRectC({(x0 + x1) * 0.5f, (y0 + y1) * 0.5f}, {(x1 - x0) * 0.5f, (y1 - y0) * 0.5f}, PANEL);
    bRectOutline({x0, y0}, {x1, y1}, 0.035f, border);
}

void drawChampionshipHUD() {
    char buf[96];
    glm::vec4 who = playerColour(g_champ.player), cream = col(PAL_CREAM);
    float left = max(0.0f, g_champ.timeLimit - (g_champ.started ? g_levelTime : 0.0f));
    int spools = (int)g_spoolsGot[0] + (int)g_spoolsGot[1] + (int)g_spoolsGot[2];
    float accuracy = g_progress > 1 ? 100.0f * champAccuracy() : 100.0f;

    drawPanel(-5.6f, -3.00f, 5.6f, -2.62f, who);
    snprintf(buf, sizeof(buf), "PLAYER %d", g_champ.player + 1);
    drawText(buf, -5.4f, -2.71f, 0.040f, who);
    snprintf(buf, sizeof(buf), "TIME %d", (int)ceilf(left));
    drawText(buf, -3.3f, -2.71f, 0.040f, left < 10.0f ? col(255, 90, 70) : cream);
    snprintf(buf, sizeof(buf), "COMBO X%d", g_combo);
    drawText(buf, -1.4f, -2.71f, 0.040f, cream);
    snprintf(buf, sizeof(buf), "SPOOLS %d/3", spools);
    drawText(buf, 0.65f, -2.71f, 0.040f, col(PAL_GOLD));
    snprintf(buf, sizeof(buf), "ACCURACY %d%%", (int)accuracy);
    drawTextRight(buf, 5.45f, -2.71f, 0.040f, cream);

    if (!g_champ.started && g_levelTime < 0.1f && !g_champ.paused)
        {
        drawPanel(-2.5f, 2.02f, 2.5f, 2.40f, who);
        drawTextCentered("CLOCK STARTS WHEN YOU MOVE", 0.0f, 2.30f, 0.036f, cream);
    }
    if (g_champ.paused) {
        drawPanel(-4.6f, -0.8f, 4.6f, 0.9f, col(PAL_GOLD));
        drawTextCentered("PAUSED", 0.0f, 0.60f, 0.09f, cream);
        drawTextCentered("CLICK OR ENTER - RESUME     ESC - QUIT MATCH", 0.0f, -0.25f, 0.045f, cream);
    }
    flushBatch(ortho2D(), false, 0);
}

void drawTurnIntro() {
    char buf[128];
    int p = g_champ.player;
    glm::vec4 who = playerColour(p), cream = col(PAL_CREAM), gold = col(PAL_GOLD);
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    drawFabricBase(false);
    drawPanel(-5.4f, -2.7f, 5.4f, 2.85f, who);
    snprintf(buf, sizeof(buf), "LEVEL %d OF %d - %s", g_levelIndex + 1, (int)g_levels.size(), L.title.c_str());
    drawTextCentered(buf, 0.0f, 2.65f, 0.065f, gold);
    snprintf(buf, sizeof(buf), "PLAYER %d, GET READY", p + 1);
    drawTextCentered(buf, 0.0f, 2.15f, 0.085f, who);
    stitchedArt(1, {0.0f, 0.55f}, 0.36f);

    // The old per-player keyboard controls block is gone: the mouse steers the
    // needle for both players, so the screen only shows the shared rules.
    drawTextCentered("MOUSE: MOVE THE NEEDLE", 0.0f, -0.58f, 0.050f, who);
    drawTextCentered("Q / BACKSPACE: UNDO ONE STITCH", 0.0f, -1.02f, 0.042f, cream);
    snprintf(buf, sizeof(buf), "TIME LIMIT %d SECONDS - 3 LIVES - 3 GOLDEN SPOOLS", (int)g_champ.timeLimit);
    drawTextCentered(buf, 0.0f, -1.58f, fitScale(buf, 0.044f, 10.2f), cream);
    if (p == 0) {
        drawTextCentered("[ AND ] CHANGE THE TIME FOR BOTH PLAYERS", 0.0f, -2.05f, 0.038f, gold);
    } else { // Tell Player 2 how the first turn ended.
        const TurnStats& first = g_champ.turn[0];
        const char* how = first.completed ? "FINISHED" : first.breaks >= 3 ? "OUT OF THREAD" : "TIME UP";
        snprintf(buf, sizeof(buf), "PLAYER 1: %s - SCORE %d TO BEAT", how, first.finalScore);
        drawTextCentered(buf, 0.0f, -2.05f, 0.040f, playerColour(0));
    }
    footer(p == 0 ? "PLAYER 1: PRESS SPACE OR CLICK TO START" : "PLAYER 2: PRESS ENTER OR CLICK TO START");
    flushBatch(ortho2D(), false, 0);
}

void drawLevelResult() {
    char buf[128];
    glm::vec4 cream = col(PAL_CREAM), gold = col(PAL_GOLD);
    int w = levelWinner();
    drawFabricBase(false);
    drawPanel(-5.6f, -2.75f, 5.6f, 2.95f, gold);
    const char* title = w < 0 ? "DRAW!" : w == 0 ? "PLAYER 1 WINS!" : "PLAYER 2 WINS!";
    drawTextCentered(title, 0.0f, 2.80f, 0.095f, w < 0 ? gold : playerColour(w));

    for (int p = 0; p < 2; ++p) {
        float x = p == 0 ? -2.8f : 2.8f;
        const TurnStats& t = g_champ.turn[p];
        snprintf(buf, sizeof(buf), "PLAYER %d   %d", p + 1, t.finalScore);
        drawTextCentered(buf, x, 2.15f, 0.065f, playerColour(p));
        stitchedArt(t.progress, {x, 1.05f}, 0.25f);

        float y = 0.20f;
        auto row = [&](const char* label, int points, const char* detail) {
            drawText(label, x - 2.45f, y, 0.034f, cream);
            drawText(detail, x - 0.05f, y, 0.034f, col(215, 190, 160));
            char num[16];
            snprintf(num, sizeof(num), "%d", points);
            drawTextRight(num, x + 2.45f, y, 0.034f, cream);
            y -= 0.29f;
        };
        char d[32];
        snprintf(d, sizeof(d), "%d%%", (int)(100.0f * (t.progress - 1) / max(1, t.total - 1)));
        row("STITCHES", t.stitchPoints, d);
        snprintf(d, sizeof(d), "%d%%", (int)lround(100.0f * t.accuracy));
        row("ACCURACY", t.accuracyBonus, d);
        row("FINISHED", t.completionBonus, t.completed ? "YES" : "NO");
        snprintf(d, sizeof(d), "%dS", (int)t.time);
        row("TIME BONUS", t.timeBonus, d);
        snprintf(d, sizeof(d), "X%d", t.bestCombo);
        row("BEST COMBO", t.comboBonus, d);
        snprintf(d, sizeof(d), "%d/3", t.spools);
        row("GOLD SPOOLS", t.spoolBonus, d);
        snprintf(d, sizeof(d), "%d", t.breaks);
        row("THREAD BREAKS", -t.breakPenalty, d);
    }
    bLine({0, 2.2f}, {0, -1.75f}, 0.03f, gold);
    snprintf(buf, sizeof(buf), "TOURNAMENT TOTAL   P1 %d  -  P2 %d", g_champ.total[0], g_champ.total[1]);
    drawTextCentered(buf, 0.0f, -2.10f, 0.048f, gold);
    drawTextCentered(w < 0 ? "NO ARTWORK COMES ALIVE ON A DRAW" : "ONLY THE WINNER'S STITCHES COME ALIVE",
                     0.0f, -2.45f, 0.038f, cream);
    footer(w < 0 ? "ENTER - CONTINUE" : "ENTER - BRING THE WINNER TO LIFE");
    flushBatch(ortho2D(), false, 0);
}

// Drawn over the living 3D scene.
void drawWinnerOverlay() {
    char buf[128];
    int w = max(0, levelWinner()), loser = 1 - w;
    drawPanel(-5.2f, 2.45f, 5.2f, 3.50f, playerColour(w));
    snprintf(buf, sizeof(buf), "PLAYER %d WINS! - YOUR STITCHES ARE ALIVE!", w + 1);
    drawTextCentered(buf, 0.0f, 3.30f, fitScale(buf, 0.062f, 10.0f), playerColour(w));
    snprintf(buf, sizeof(buf), "%s - SCORE %d TO %d", g_levels[(size_t)g_levelIndex].title.c_str(),
             g_champ.turn[w].finalScore, g_champ.turn[loser].finalScore);
    drawTextCentered(buf, 0.0f, 2.80f, 0.042f, col(PAL_CREAM));

    // The other player's work stays as flat stitching.
    stitchedArt(g_champ.turn[loser].progress, {-4.8f, -1.95f}, 0.20f);
    snprintf(buf, sizeof(buf), "PLAYER %d - STITCHED", loser + 1);
    drawPanel(-6.0f, -2.90f, -3.6f, -2.58f, playerColour(loser));
    drawTextCentered(buf, -4.8f, -2.66f, fitScale(buf, 0.032f, 2.2f), playerColour(loser));
    drawPanel(-1.8f, -3.40f, 3.0f, -2.92f, col(PAL_GOLD));
    const char* next = g_tNow - g_champ.quitAsked < 3.0f ? "ESC AGAIN - QUIT"
                     : g_levelIndex + 1 < (int)g_levels.size() ? "ENTER - NEXT LEVEL" : "ENTER - CHAMPION";
    drawTextCentered(next, 0.6f, -3.05f, 0.046f, col(PAL_CREAM));
    flushBatch(ortho2D(), false, 0);
    drawFadeOverlay();
}

void drawFinalResult() {
    char buf[128];
    glm::vec4 cream = col(PAL_CREAM), gold = col(PAL_GOLD);
    int w = overallWinner();
    drawFabricBase(false);
    drawPanel(-5.2f, -2.75f, 5.2f, 2.95f, gold);
    drawTextCentered("KANTHA CHAMPIONSHIP", 0.0f, 2.70f, 0.075f, gold);
    const char* title = w < 0 ? "OVERALL DRAW!" : w == 0 ? "PLAYER 1 IS THE CHAMPION!" : "PLAYER 2 IS THE CHAMPION!";
    drawTextCentered(title, 0.0f, 2.10f, 0.080f, w < 0 ? cream : playerColour(w));

    drawText("LEVEL", -4.3f, 1.35f, 0.048f, gold);
    drawTextRight("PLAYER 1", 1.4f, 1.35f, 0.048f, playerColour(0));
    drawTextRight("PLAYER 2", 4.3f, 1.35f, 0.048f, playerColour(1));
    float y = 0.90f;
    for (size_t i = 0; i < g_champ.history.size(); ++i, y -= 0.36f) {
        drawText(g_levels[i].title, -4.3f, y, 0.044f, cream);
        snprintf(buf, sizeof(buf), "%d", g_champ.history[i].x);
        drawTextRight(buf, 1.4f, y, 0.044f, cream);
        snprintf(buf, sizeof(buf), "%d", g_champ.history[i].y);
        drawTextRight(buf, 4.3f, y, 0.044f, cream);
    }
    bLine({-4.3f, -0.98f}, {4.3f, -0.98f}, 0.035f, gold);
    drawText("TOTAL SCORE", -4.3f, -1.20f, 0.055f, gold);
    drawText("LEVELS WON", -4.3f, -1.70f, 0.055f, gold);
    for (int p = 0; p < 2; ++p) {
        float x = p == 0 ? 1.4f : 4.3f;
        snprintf(buf, sizeof(buf), "%d", g_champ.total[p]);
        drawTextRight(buf, x, -1.20f, 0.055f, playerColour(p));
        snprintf(buf, sizeof(buf), "%d", g_champ.levelsWon[p]);
        drawTextRight(buf, x, -1.70f, 0.055f, playerColour(p));
    }
    drawTextCentered("THE CHAMPION IS DECIDED BY TOTAL SCORE", 0.0f, -2.30f, 0.036f, cream);
    footer("ENTER - BACK TO MENU");

    // Falling gold and colour flecks for the champion.
    for (int i = 0; w >= 0 && i < 40; ++i) {
        float x = -6.2f + fmodf(i * 2.71f, 12.4f);
        float fy = 3.5f - fmodf(g_tNow * 0.8f + i * 0.61f, 7.0f);
        if (fabsf(x) > 5.3f) bDisc({x, fy}, 0.07f, i % 2 ? gold : playerColour(w), 8);
    }
    flushBatch(ortho2D(), false, 0);
}

// ===== main.cpp ==========================================================
/*
 * STITCH IT ALIVE!
 * Application lifecycle: GLFW and OpenGL initialization, the main loop, and resource cleanup.
 */


void shutdownApp() {
    g_cube.cleanup(); g_sphere.cleanup(); g_pyramid.cleanup(); g_plane.cleanup(); g_cylinder.cleanup();
    g_lit = Shader();
    g_simple = Shader();
    glDeleteTextures(1, &g_texCloth);
    glDeleteTextures(1, &g_texNoise);
    glDeleteBuffers(1, &g_bVBO);
    glDeleteVertexArrays(1, &g_bVAO);
    glfwDestroyWindow(g_window);
    glfwTerminate();
}

// ---------------------------------------------------------------------------
// Application entry point
// ---------------------------------------------------------------------------
int main() {
    if (!glfwInit()) {
        printf("Failed to initialize GLFW\n");
        return -1;
    }
    glfwWindowHint(GLFW_SAMPLES, 4); // Request 4x multisample anti-aliasing.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    g_window = glfwCreateWindow(SCR_W, SCR_H, "Stitch It Alive!", nullptr, nullptr);
    if (!g_window) {
        printf("Failed to create GLFW window\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(g_window);
    glfwSetKeyCallback(g_window, keyCallback);
    glfwSetMouseButtonCallback(g_window, mouseButtonCallback);
    glfwSwapInterval(1);   // Enable double buffering and vertical synchronization.

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        printf("Failed to initialize GLAD\n");
        glfwTerminate();
        return -1;
    }
    updateViewport();
    glDisable(GL_CULL_FACE);
    glEnable(GL_MULTISAMPLE); // Enable multisample anti-aliasing for smooth edges.

    // Initialize shader programs
    if (!g_lit.init(LIT_VERT, LIT_FRAG, "lit") || !g_simple.init(SIMPLE_VERT, SIMPLE_FRAG, "simple")) {
        printf("Failed to compile shaders\n");
        glfwTerminate();
        return -1;
    }

    // Create procedural textures and mesh objects
    g_texCloth = makeClothTexture();
    g_texNoise = makeNoiseTexture();
    g_cube = makeCube();
    g_sphere = makeSphere(1.0f, 28, 18);
    g_pyramid = makePyramid();
    g_plane = makePlane(6.0f, 4.0f);
    g_cylinder = makeCylinder(28);
    initBatch();

    // Initialize levels and keyboard state snapshots
    g_levels = buildLevels();
    loadLevel(0);
    g_screen = MENU;
    g_curKeys.assign(GLFW_KEY_LAST + 1, 0);
    g_prevKeys.assign(GLFW_KEY_LAST + 1, 0);

    printf("========================================\n");
    printf(" STITCH IT ALIVE!\n");
    printf(" ENTER: 2-player championship.\n");
    printf(" 1-5: single-player practice. H: help and controls.\n");
    printf(" Stay on the dashed path to keep the thread intact.\n");
    printf(" U undo stitch, R restart, ESC menu.\n");
    printf("========================================\n");

    double lastTime = glfwGetTime();
    while (!glfwWindowShouldClose(g_window)) {
        double now = glfwGetTime();
        float dt = (float)min(0.05, now - lastTime);
        lastTime = now;
        g_tNow = (float)now;
        glfwPollEvents();
        updateViewport();

        // Update keyboard snapshots for edge detection
        g_prevKeys = g_curKeys;
        for (int k = GLFW_KEY_SPACE; k <= GLFW_KEY_LAST; ++k)
            g_curKeys[(size_t)k] = (glfwGetKey(g_window, k) == GLFW_PRESS) ? 1 : 0;

        // A screen-changing key, such as 1 in the menu, must not also
        // trigger gameplay input in the same frame. This also prevents the
        // number keys from accidentally toggling lighting when a level starts.
        Screen screenBeforeKeys = g_screen;
        handleDiscreteKeys();
        if (g_screen == PLAY && screenBeforeKeys == PLAY) updatePlay(dt);
        else if (g_screen == CELEBRATE && screenBeforeKeys == CELEBRATE) g_celebrateTime += dt;

        // Track time on the current screen for fade transitions
        static Screen prevScreen = MENU;
        if (g_screen != prevScreen) { g_screenTime = 0.0f; prevScreen = g_screen; }
        else g_screenTime += dt;

        renderFrame();
        clearKeyEvents(); // Handle each press event once in a single frame.
        glfwSwapBuffers(g_window);
    }

    shutdownApp();
    return 0;
}
