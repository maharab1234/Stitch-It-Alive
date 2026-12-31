/*
 * STITCH IT ALIVE!
 * Two-player championship rules: turns, measurement, scoring, and winners.
 * This file has no drawing code, so it can be tested without a window.
 */

#include "kantha_common.h"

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
