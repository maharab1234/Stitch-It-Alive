/*
 * STITCH IT ALIVE!
 * Fade transitions and the top-level screen switch.
 */

#include "kantha_common.h"

// Short fade used when the screen changes. renderFrame skips it on the
// celebration screen so the animated scene is never darkened by a fade.
void drawFadeOverlay() {
    if (g_screenTime > 0.35f) return;
    float a = 0.85f * (1.0f - smoothstepf(g_screenTime / 0.35f));
    bRectC({0, 0}, {6.4f, 3.6f}, glm::vec4(0.05f, 0.03f, 0.04f, a));
    flushBatch(ortho2D(), false, 0);
}

void renderFrame() {
    updateViewport();
    setViewport();
    glClearColor(0.12f, 0.08f, 0.09f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Exactly one screen is drawn per frame; the fade below covers
    // the switch itself when the next screen appears.
    switch (g_screen) {
    case MENU:
        glEnable(GL_DEPTH_TEST);
        renderKitCorner(g_tNow);
        glDisable(GL_DEPTH_TEST);
        drawMenu();
        break;
    case HELP:
        drawHelp();
        break;
    case PLAY:
        drawFabricBase();
        drawPathAndNeedle();
        if (g_champ.active) drawChampionshipHUD();
        else drawHUD();
        break;
    case CELEBRATE:
        renderCelebrate();
        break;
    case GAMEOVER:
        drawGameOver();
        break;
    case TURN_INTRO:
        drawTurnIntro();
        break;
    case LEVEL_RESULT:
        drawLevelResult();
        break;
    case FINAL_RESULT:
        drawFinalResult();
        break;
    }
    if (g_screen != CELEBRATE) drawFadeOverlay();
}
