/*
 * STITCH IT ALIVE!
 * Midpoint circle, Bresenham line, and required OpenGL primitive demonstrations.
 */

#include "kantha_common.h"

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
