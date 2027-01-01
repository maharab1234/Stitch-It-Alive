/*
 * STITCH IT ALIVE!
 * Heads-up display: score, lives, time, progress, golden spools, and hints.
 */

#include "kantha_common.h"

void drawHUD() {
    if (g_levels.empty()) return;
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    int total = (int)L.path.size();
    // Progress is 0-based (g_progress - 1); max(1, ...) guards the
    // percentage against a one-point path dividing by zero.
    int pct = (int)(100.0f * (g_progress - 1) / max(1, total - 1));
    int spools = (int)g_spoolsGot[0] + (int)g_spoolsGot[1] + (int)g_spoolsGot[2];
    char buf[96];

    // Top status strip.
    bRectC({0, 3.32f}, {6.4f, 0.27f}, glm::vec4(0.14f, 0.07f, 0.07f, 0.90f));
    snprintf(buf, sizeof(buf), "LEVEL %d  -  %s", g_levelIndex + 1, L.title.c_str());
    drawText(buf, -6.05f, 3.21f, 0.040f, col(PAL_CREAM));
    snprintf(buf, sizeof(buf), "SCORE %d", g_score);
    drawTextCentered(buf, 0.0f, 3.21f, 0.044f, col(PAL_GOLD));
    snprintf(buf, sizeof(buf), "TIME %dS", (int)g_levelTime);
    drawTextRight(buf, 6.05f, 3.21f, 0.040f, col(PAL_CREAM));

    // Lives shown as thread strands and golden spools collected.
    for (int i = 0; i < 3; ++i) {
        glm::vec2 p(-5.72f + i * 0.32f, 2.92f);
        bool alive = i < g_lives;
        bLine(p - glm::vec2(0.10f, 0), p + glm::vec2(0.10f, 0), 0.055f,
              alive ? col(L.thread) : glm::vec4(0.45f, 0.40f, 0.36f, 0.6f));
        bRing({4.72f + i * 0.34f, 2.92f}, 0.10f, 0.035f,
              g_spoolsGot[i] ? col(PAL_GOLD) : glm::vec4(0.55f, 0.45f, 0.35f, 0.7f), 18);
    }
    snprintf(buf, sizeof(buf), "SPOOLS %d/3", spools);
    drawText(buf, 3.35f, 2.80f, 0.034f, col(PAL_GOLD));

    // Progress bar along the bottom edge.
    drawPanel(-5.6f, -3.00f, 5.6f, -2.62f, col(PAL_GOLD));
    bRectC({-1.4f, -2.81f}, {3.8f, 0.085f}, glm::vec4(0.35f, 0.25f, 0.20f, 0.6f));
    bRectC({-5.2f + 3.8f * pct / 100.0f, -2.81f}, {3.8f * pct / 200.0f, 0.085f},
           col(L.thread));
    snprintf(buf, sizeof(buf), "%d%%", pct);
    drawTextRight(buf, 1.0f, -2.92f, 0.038f, col(PAL_CREAM));
    snprintf(buf, sizeof(buf), "V %s   U UNDO   R RESTART   ESC MENU",
             g_board3D ? "3D" : "2D");
    drawTextRight(buf, 5.4f, -2.92f, 0.032f, col(PAL_CREAM));

    // Red pulse when the thread snaps.
    if (g_flashTimer > 0.0f) {
        float a = 0.30f * clampf(g_flashTimer / 0.6f, 0.0f, 1.0f);
        bRectC({0, 0}, {6.4f, 3.6f}, glm::vec4(0.85f, 0.10f, 0.08f, a));
    }
    flushBatch(ortho2D(), false, 0);
}
