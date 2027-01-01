/*
 * STITCH IT ALIVE!
 * The "ALIVE" celebration screen: 3D scene choice, confetti, and overlay.
 */

#include "kantha_common.h"

void drawCelebrateOverlay() {
    char buf[128];
    glm::vec4 cream = col(PAL_CREAM), gold = col(PAL_GOLD);
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    drawPanel(-5.2f, 2.44f, 5.2f, 3.48f, gold);
    drawTextCentered("YOUR STITCHES ARE ALIVE!", 0.0f, 3.22f, 0.075f, gold);
    snprintf(buf, sizeof(buf), "%s - %s", L.title.c_str(), L.hint.c_str());
    drawTextCentered(buf, 0.0f, 2.72f, fitScale(buf, 0.042f, 9.8f), cream);

    drawPanel(-5.5f, -3.38f, 5.5f, -2.78f, col(PAL_CRIMSON));
    const char* footer = "CLICK / ENTER - CONTINUE     ESC - MENU";
    drawTextCentered(footer, 0.0f, -3.20f, fitScale(footer, 0.044f, 10.5f), cream);

    // Falling confetti flecks in the palette of the completed design.
    // Positions wrap with fmodf, so the fall loops without any state.
    for (int i = 0; i < 48; ++i) {
        float x = -6.2f + fmodf(i * 1.73f, 12.4f);
        float y = 3.4f - fmodf(g_celebrateTime * (0.65f + (i % 5) * 0.14f) + i * 0.53f, 7.0f);
        glm::vec4 c = (i % 3 == 0) ? gold : (i % 3 == 1) ? col(PAL_CRIMSON) : col(L.thread);
        bRectC({x, y}, {0.045f, 0.09f}, c);
    }
    flushBatch(ortho2D(), false, 0);
    drawFadeOverlay();
}

void renderCelebrate() {
    setViewport();
    glClearColor(0.09f, 0.05f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // Warm cloth-toned backdrop behind the living sculpture.
    for (int i = 0; i < 10; ++i) {
        float t = i / 9.0f;
        bRectC({0, 3.6f - i * 0.8f}, {6.4f, 0.42f},
               mixCol(glm::vec4(0.12f, 0.07f, 0.11f, 1.0f), glm::vec4(0.32f, 0.18f, 0.16f, 1.0f), t));
    }
    flushBatch(ortho2D(), false, 0);

    glm::mat4 savedView = g_view, savedProj = g_proj;
    glm::vec3 savedCam = g_camPos;
    g_camPos = glm::vec3(0.0f, 4.6f, 9.2f);
    g_view = glm::lookAt(g_camPos, glm::vec3(0.0f, 1.35f, 0.0f), glm::vec3(0, 1, 0));
    g_proj = glm::perspective(glm::radians(42.0f), WORLD_W / WORLD_H, 0.1f, 100.0f);
    g_sceneXform = glm::mat4(1.0f);
    g_sceneDecor = true;

    glEnable(GL_DEPTH_TEST);
    glClear(GL_DEPTH_BUFFER_BIT);
    float t = g_celebrateTime;
    // The level being finished chooses which creature comes alive.
    AliveType kind = g_levels.empty() ? ALIVE_FLOWER : g_levels[(size_t)g_levelIndex].alive;
    switch (kind) {
        case ALIVE_FISH:      drawAliveFish(t); break;
        case ALIVE_BUTTERFLY: drawAliveButterfly(t); break;
        case ALIVE_HEART:     drawAliveHeart(t); break;
        case ALIVE_BIRD:      drawAliveBird(t); break;
        case ALIVE_KANTHA:    drawAliveKantha(t); break;
        default:              drawAliveFlower(t); break;
    }
    glDisable(GL_DEPTH_TEST);

    g_view = savedView;
    g_proj = savedProj;
    g_camPos = savedCam;
    g_sceneXform = glm::mat4(1.0f);

    if (g_champ.active && levelWinner() >= 0) drawWinnerOverlay();
    else drawCelebrateOverlay();
}
