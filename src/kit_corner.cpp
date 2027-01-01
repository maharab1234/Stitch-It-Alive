/*
 * STITCH IT ALIVE!
 * Small animated 3D sewing-kit corner displayed on the main menu.
 */

#include "kantha_common.h"

// Draws the small 3D sewing kit into the bottom-right corner of the
// menu. A scissor rectangle clips the corner viewport, and the normal
// camera matrices are restored before returning to the 2D menu.
void renderKitCorner(float t) {
    if (!g_lit.ID || g_fbW <= 0 || g_fbH <= 0) return;
    int cw = max(1, (int)(g_fbW * 0.30f)), ch = max(1, (int)(g_fbH * 0.42f));
    int cx = g_vpX + g_fbW - cw, cy = g_vpY + g_fbH - ch;
    glEnable(GL_SCISSOR_TEST);
    glScissor(cx, cy, cw, ch);
    glViewport(cx, cy, cw, ch);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    glm::mat4 view = glm::lookAt(glm::vec3(2.6f, 2.1f, 3.4f), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
    glm::mat4 proj = glm::perspective(glm::radians(42.0f), cw / (float)ch, 0.1f, 30.0f);
    glm::mat4 savedView = g_view, savedProj = g_proj;
    glm::vec3 savedCam = g_camPos;
    g_view = view;
    g_proj = proj;
    g_camPos = glm::vec3(2.6f, 2.1f, 3.4f);

    float spin = t * 0.55f;
    // Wooden pin cushion box with a slow orbiting spool and needle.
    drawShape(g_cube, glm::mat4(1.0f), {0, -0.55f, 0}, spin * 0.35f,
              {1.05f, 0.42f, 1.05f}, {0.46f, 0.20f, 0.18f});
    drawShape(g_sphere, Rym(spin), {0, -0.18f, 0}, 0, {0.52f, 0.32f, 0.52f},
              {0.88f, 0.34f, 0.42f});
    drawShape(g_cylinder, Rym(spin * 1.4f) * Tm(0.85f, 0.1f, 0) * Rzm(0.35f),
              glm::vec3(0), 0, {0.32f, 0.62f, 0.32f}, {0.92f, 0.72f, 0.28f});
    drawShape(g_sphere, Rym(spin * 1.4f) * Tm(0.85f, 0.1f, 0) * Rzm(0.35f),
              {0, 0.36f, 0}, 0, {0.34f, 0.08f, 0.34f}, {0.35f, 0.16f, 0.14f});
    drawShape(g_pyramid, Rym(-spin * 0.8f) * Tm(-0.85f, 0.25f, 0.25f) * Rzm(0.55f),
              glm::vec3(0), 0, {0.12f, 0.12f, 0.85f}, {0.82f, 0.86f, 0.92f});

    g_view = savedView;
    g_proj = savedProj;
    g_camPos = savedCam;
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_SCISSOR_TEST);
    setViewport();
}
