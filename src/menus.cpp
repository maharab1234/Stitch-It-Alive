/*
 * STITCH IT ALIVE!
 * Main menu, help screen, decoration, and game-over screens.
 */

#include "kantha_common.h"

namespace {
// Shared cloth background for the menu screens. The UVs repeat the
// woven texture (6 by 3.4 tiles) instead of stretching one copy.
void clothBackdrop() {
    bQuadUV({-6.4f, -3.6f}, {6.4f, -3.6f}, {6.4f, 3.6f}, {-6.4f, 3.6f},
            {0, 0}, {6, 0}, {6, 3.4f}, {0, 3.4f}, glm::vec4(1.0f));
    flushBatch(ortho2D(), true, g_texCloth);
    for (int i = 0; i < 8; ++i) {
        float t = i / 7.0f;
        bRectC({0, 3.4f - i * 0.95f}, {6.4f, 0.5f},
               mixCol(glm::vec4(1.0f, 0.98f, 0.93f, 0.14f),
                      glm::vec4(0.88f, 0.72f, 0.52f, 0.14f), t));
    }
    bRectC({0, 3.34f}, {6.4f, 0.26f}, col(PAL_CRIMSON));
    bRectC({0, -3.34f}, {6.4f, 0.26f}, col(PAL_CRIMSON));
    bRectC({-6.14f, 0}, {0.26f, 3.6f}, col(PAL_CRIMSON));
    bRectC({6.14f, 0}, {0.26f, 3.6f}, col(PAL_CRIMSON));
    bRectOutline({-5.76f, -3.02f}, {5.76f, 3.02f}, 0.045f, col(PAL_GOLD));
}
} // namespace

void drawMenuDeco() {
    // Drifting thread loops and small embroidered flowers around the title panel.
    for (int i = 0; i < 10; ++i) {
        float phase = g_tNow * 0.6f + i * 1.7f;
        float x = -5.2f + i * 1.15f;
        float y = 2.55f + 0.10f * sinf(phase);
        bRing({x, y}, 0.13f + 0.02f * sinf(phase), 0.03f,
              i % 2 ? col(PAL_GOLD) : col(PAL_CRIMSON), 18);
    }
    drawMiniFlower({-5.10f, -2.30f}, 0.40f, col({220, 90, 120}), col(PAL_GOLD));
    drawMiniFlower({5.10f, -2.30f}, 0.40f, col({90, 160, 220}), col(PAL_GOLD));
    for (float x = -5.3f; x < 5.2f; x += 0.5f)
        bLine({x, -2.86f}, {x + 0.25f, -2.86f}, 0.05f, col(PAL_GOLD));
}

void drawMenu() {
    char buf[128];
    clothBackdrop();
    drawMenuDeco();
    drawPanel(-5.25f, -2.65f, 5.25f, 2.40f, col(PAL_GOLD));
    drawTextCentered("STITCH IT ALIVE!", 0.0f, 2.05f, 0.135f, col(PAL_CRIMSON));
    drawTextCentered("NAKSHI KANTHA EMBROIDERY  -  COMPUTER GRAPHICS PROJECT",
                     0.0f, 1.48f, fitScale("NAKSHI KANTHA EMBROIDERY  -  COMPUTER GRAPHICS PROJECT",
                                           0.045f, 9.8f), col(PAL_INDIGO));

    // Practice level cards.
    const char* names[5] = {"FLOWER", "FISH", "BUTTERFLY", "BIRD", "NAKSHI KANTHA"};
    for (int i = 0; i < 5 && i < (int)g_levels.size(); ++i) {
        float x = -4.05f + i * 2.02f;
        bRectC({x, 0.42f}, {0.92f, 0.95f}, glm::vec4(1.0f, 0.97f, 0.90f, 0.92f));
        bRectOutline({x - 0.92f, -0.53f}, {x + 0.92f, 1.37f}, 0.04f, col(g_levels[(size_t)i].thread));
        snprintf(buf, sizeof(buf), "%d", i + 1);
        drawTextCentered(buf, x, 1.12f, 0.085f, col(PAL_CRIMSON));
        drawMiniFlower({x, 0.42f}, 0.36f, col(g_levels[(size_t)i].thread), col(PAL_GOLD));
        drawTextCentered(names[i], x, -0.36f, fitScale(names[i], 0.032f, 1.72f), col(PAL_INDIGO));
    }
    drawTextCentered("PRESS 1 - 5 FOR PRACTICE", 0.0f, -0.82f, 0.044f, col(PAL_INDIGO));

    drawPanel(-3.45f, -1.90f, 3.45f, -1.12f, col(PAL_TEAL));
    drawTextCentered("ENTER / C - TWO-PLAYER CHAMPIONSHIP", 0.0f, -1.52f, 0.052f, col(PAL_TEAL));
    drawTextCentered("H - HELP AND CONTROLS          ESC - QUIT",
                     0.0f, -2.24f, 0.042f, col(PAL_INDIGO));
    flushBatch(ortho2D(), false, 0);
    drawFadeOverlay();
}

void drawHelp() {
    char buf[128];
    clothBackdrop();
    drawPanel(-5.45f, -2.85f, 5.45f, 2.85f, col(PAL_GOLD));
    drawTextCentered("HOW TO PLAY", 0.0f, 2.58f, 0.095f, col(PAL_CRIMSON));
    drawTextCentered("Guide the needle along the dashed path to bring the embroidery to life.",
                     0.0f, 2.18f, fitScale("Guide the needle along the dashed path to bring the embroidery to life.",
                                           0.040f, 10.2f), col(PAL_INDIGO));

    const char* left[] = {
        "MOUSE / WASD / ARROWS - MOVE NEEDLE",
        "U OR BACKSPACE - UNDO ONE STITCH",
        "R - RESTART THE LEVEL",
        "V - SWITCH 2D / 3D BOARD VIEW",
        "1 2 3 - TOGGLE AMBIENT / DIFFUSE / SPECULAR",
        "ENTER / SPACE / CLICK - CONTINUE",
        "ESC - MENU"
    };
    float y = 1.64f;
    for (const char* line : left) {
        drawText(line, -5.0f, y, 0.038f, col(PAL_INDIGO));
        y -= 0.34f;
    }

    drawText("SCORING", 1.0f, 1.64f, 0.050f, col(PAL_CRIMSON));
    const char* right[] = {
        "EACH STITCH: 10 + COMBO BONUS",
        "GOLDEN SPOOL: +250 POINTS",
        "THREAD BREAK: -250 POINTS",
        "3 LIVES PER DESIGN",
        "COMPLETE 5 DESIGNS TO WIN"
    };
    y = 1.28f;
    for (const char* line : right) {
        drawText(line, 1.0f, y, 0.035f, col(PAL_INDIGO));
        y -= 0.34f;
    }
    drawPanel(-3.0f, -2.55f, 3.0f, -2.02f, col(PAL_TEAL));
    drawTextCentered("H OR ESC - BACK TO MENU", 0.0f, -2.35f, 0.050f, col(PAL_TEAL));
    snprintf(buf, sizeof(buf), "3D WORLD: MESHES, SHADERS, TEXTURES, LIGHTING AND CELEBRATIONS");
    drawTextCentered(buf, 0.0f, -2.75f, fitScale(buf, 0.032f, 10.0f), col(110, 85, 70));
    flushBatch(ortho2D(), false, 0);
    drawFadeOverlay();
}

void drawGameOver() {
    char buf[128];
    clothBackdrop();
    drawPanel(-4.8f, -2.55f, 4.8f, 2.55f, col(PAL_CRIMSON));
    drawTextCentered("THREAD BROKEN!", 0.0f, 2.05f, 0.115f, col(PAL_CRIMSON));
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    snprintf(buf, sizeof(buf), "%s  -  SCORE %d", L.title.c_str(), g_score);
    drawTextCentered(buf, 0.0f, 1.32f, 0.062f, col(PAL_INDIGO));
    int pct = (int)(100.0f * (g_progress - 1) / max(1, (int)L.path.size() - 1));
    snprintf(buf, sizeof(buf), "STITCHED %d%%", pct);
    drawTextCentered(buf, 0.0f, 0.78f, 0.052f, col(PAL_TEAL));
    drawTextCentered("ENTER / R - TRY AGAIN", 0.0f, -0.35f, 0.060f, col(PAL_GOLD));
    drawTextCentered("ESC - BACK TO MENU", 0.0f, -1.05f, 0.050f, col(PAL_INDIGO));
    flushBatch(ortho2D(), false, 0);
    drawFadeOverlay();
}
