/*
 * STITCH IT ALIVE!
 * Fabric, stitch path, needle, and two-dimensional board drawing.
 */

#include "kantha_common.h"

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
