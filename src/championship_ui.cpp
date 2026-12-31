/*
 * STITCH IT ALIVE!
 * Championship screens: turn guide, HUD, results, winner banner, and champion.
 */

#include "kantha_common.h"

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
