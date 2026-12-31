/*
 * STITCH IT ALIVE!
 * Level initialization, restart, thread break, and undo operations.
 */

#include "kantha_common.h"

void loadLevel(int index) {
    if (g_levels.empty()) return;
    g_levelIndex = max(0, min(index, (int)g_levels.size() - 1));
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    g_needlePos = L.path[0];
    g_needleVel = glm::vec2(0.0f);
    g_needleDir = PI * 0.5f;
    g_progress = 1;
    g_lives = 3;
    g_offPathTime = 0.0f;
    g_graceTimer = 1.5f;
    g_flashTimer = 0.0f;
    g_levelTime = 0.0f;
    g_score = 0;
    g_combo = 0;
    g_comboTimer = 0.0f;
    g_spoolsGot[0] = g_spoolsGot[1] = g_spoolsGot[2] = false;
    g_spoolMsgTimer = 0.0f;
    g_spoolMsgPos = glm::vec2(0.0f);
    g_spoolMsgValue = 0;
    g_threadTrail.clear();
    g_stitchScores.clear();
    g_undoHistory.clear();
    releaseMouse();
}

void startLevel(int index) {
    loadLevel(index);
    g_screen = PLAY;
}

void resetNeedleToStitch() {
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    g_needlePos = L.path[(size_t)max(0, g_progress - 1)];
    g_needleVel = glm::vec2(0.0f);
    g_threadTrail.clear();
    releaseMouse();
}

void breakThread() {
    // Thread break: remove one life and return the needle to the last valid stitch.
    g_lives -= 1;
    g_flashTimer = 0.6f;
    g_offPathTime = 0.0f;
    g_graceTimer = 1.2f;
    resetNeedleToStitch();
    if (g_lives <= 0) {
        if (g_champ.active) champEndTurn();
        else g_screen = GAMEOVER;
    }
}

void recordUndoSnapshot() {
    StitchSnapshot snapshot;
    snapshot.progress = g_progress;
    snapshot.score = g_score;
    snapshot.combo = g_combo;
    snapshot.comboTimer = g_comboTimer;
    for (int i = 0; i < 3; ++i) snapshot.spoolsGot[i] = g_spoolsGot[i];
    snapshot.spoolMsgTimer = g_spoolMsgTimer;
    snapshot.spoolMsgPos = g_spoolMsgPos;
    snapshot.spoolMsgValue = g_spoolMsgValue;
    snapshot.stitchScores = g_stitchScores;
    g_undoHistory.push_back(snapshot);
}

void undoStitch() {
    if (g_progress <= 1 || g_undoHistory.empty()) return;
    const StitchSnapshot snapshot = g_undoHistory.back();
    g_undoHistory.pop_back();
    g_progress = snapshot.progress;
    g_score = snapshot.score;
    g_combo = snapshot.combo;
    g_comboTimer = snapshot.comboTimer;
    for (int i = 0; i < 3; ++i) g_spoolsGot[i] = snapshot.spoolsGot[i];
    g_spoolMsgTimer = snapshot.spoolMsgTimer;
    g_spoolMsgPos = snapshot.spoolMsgPos;
    g_spoolMsgValue = snapshot.spoolMsgValue;
    g_stitchScores = snapshot.stitchScores;
    resetNeedleToStitch();
    g_offPathTime = 0.0f;
    g_graceTimer = 0.8f;
}
