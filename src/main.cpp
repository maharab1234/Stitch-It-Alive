/*
 * STITCH IT ALIVE!
 * Window creation, GPU resource initialization, main loop, and cleanup.
 */

#include "kantha_common.h"

namespace {
// Builds every GPU resource once at startup: shaders, the 2D batch
// buffers, both procedural textures, and all primitive meshes.
bool initGLResources() {
    if (!g_lit.compile(LIT_VERT, LIT_FRAG)) return false;
    if (!g_simple.compile(SIMPLE_VERT, SIMPLE_FRAG)) return false;
    initBatch();
    g_texCloth = makeClothTexture();
    g_texNoise = makeNoiseTexture();
    g_cube = makeCube();
    g_sphere = makeSphere(1.0f, 24, 16);
    g_pyramid = makePyramid();
    g_plane = makePlane(1.0f, 1.0f);
    g_cylinder = makeCylinder(24);
    return true;
}
} // namespace

void shutdownApp() {
    g_cube.dispose();
    g_sphere.dispose();
    g_pyramid.dispose();
    g_plane.dispose();
    g_cylinder.dispose();
    if (g_texCloth) glDeleteTextures(1, &g_texCloth);
    if (g_texNoise) glDeleteTextures(1, &g_texNoise);
    g_texCloth = g_texNoise = 0;
    glDeleteBuffers(1, &g_bVBO);
    glDeleteVertexArrays(1, &g_bVAO);
    g_bVBO = g_bVAO = 0;
    g_lit.dispose();
    g_simple.dispose();
    if (g_window) glfwDestroyWindow(g_window);
    g_window = nullptr;
    glfwTerminate();
}

int main() {
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW.\n");
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    g_window = glfwCreateWindow(SCR_W, SCR_H, "Stitch It Alive!", nullptr, nullptr);
    if (!g_window) {
        fprintf(stderr, "Failed to create the GLFW window.\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(g_window);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        fprintf(stderr, "Failed to initialize GLAD.\n");
        shutdownApp();
        return 1;
    }
    glfwSetKeyCallback(g_window, keyCallback);
    glfwSetMouseButtonCallback(g_window, mouseButtonCallback);

    if (!initGLResources()) {
        fprintf(stderr, "Failed to compile shaders.\n");
        shutdownApp();
        return 1;
    }
    g_curKeys.assign(GLFW_KEY_LAST + 1, 0);
    g_prevKeys.assign(GLFW_KEY_LAST + 1, 0);
    g_levels = buildLevels();
    loadLevel(0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    updateViewport();

    double prev = glfwGetTime();
    Screen lastScreen = g_screen;
    while (!glfwWindowShouldClose(g_window)) {
        double now = glfwGetTime();
        // Clamping dt keeps a long frame from teleporting the needle.
        float dt = (float)min(now - prev, 0.05);
        prev = now;
        g_tNow += dt;
        if (g_screen != lastScreen) { g_screenTime = 0.0f; lastScreen = g_screen; }
        g_screenTime += dt;

        g_prevKeys = g_curKeys;
        for (size_t i = 0; i < g_curKeys.size(); ++i)
            g_curKeys[i] = (char)glfwGetKey(g_window, (int)i);

        handleDiscreteKeys();
        if (g_screen == PLAY) updatePlay(dt);
        if (g_screen == CELEBRATE) g_celebrateTime += dt;

        renderFrame();
        clearKeyEvents();
        glfwSwapBuffers(g_window);
        glfwPollEvents();
    }
    shutdownApp();
    return 0;
}
