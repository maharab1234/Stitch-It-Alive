/*
 * STITCH IT ALIVE!
 * Automated state tests for snapshot-based undo.
 */

#include "kantha_common.h"

#include <cmath>
#include <iostream>

namespace {

bool expect(bool condition, const char* message) {
    if (!condition) std::cerr << "FAIL: " << message << '\n';
    return condition;
}

bool near(float a, float b) {
    return std::fabs(a - b) < 0.0001f;
}

bool samePoint(const glm::vec2& a, const glm::vec2& b) {
    return near(a.x, b.x) && near(a.y, b.y);
}

} // namespace

int main() {
    bool ok = true;
    g_levels = buildLevels();
    loadLevel(0);

    // Establish a known pre-stitch state, including a golden-spool bonus state.
    g_progress = 2;
    g_score = 100;
    g_combo = 4;
    g_comboTimer = 0.7f;
    g_spoolsGot[0] = true;
    g_spoolsGot[1] = false;
    g_spoolsGot[2] = true;
    g_spoolMsgTimer = 0.4f;
    g_spoolMsgPos = glm::vec2(1.25f, 2.5f);
    g_spoolMsgValue = 250;
    g_stitchScores = {11, 12};
    recordUndoSnapshot();

    // Simulate a later stitch and a newly collected golden spool.
    g_progress = 3;
    g_score = 380;
    g_combo = 5;
    g_comboTimer = 1.2f;
    g_spoolsGot[1] = true;
    g_spoolMsgTimer = 1.0f;
    g_spoolMsgPos = spoolPos(1);
    g_spoolMsgValue = 250;
    g_stitchScores.push_back(30);

    undoStitch();
    ok &= expect(g_progress == 2, "progress was not restored");
    ok &= expect(g_score == 100, "score and spool bonus were not restored");
    ok &= expect(g_combo == 4, "combo was not restored");
    ok &= expect(near(g_comboTimer, 0.7f), "combo timer was not restored");
    ok &= expect(g_spoolsGot[0] && !g_spoolsGot[1] && g_spoolsGot[2], "golden-spool flags were not restored");
    ok &= expect(near(g_spoolMsgTimer, 0.4f), "bonus-message timer was not restored");
    ok &= expect(samePoint(g_spoolMsgPos, glm::vec2(1.25f, 2.5f)), "bonus-message position was not restored");
    ok &= expect(g_spoolMsgValue == 250, "bonus-message value was not restored");
    ok &= expect(g_stitchScores == vector<int>({11, 12}), "stitch score history was not restored");
    ok &= expect(g_undoHistory.empty(), "undo history was not popped");
    ok &= expect(samePoint(g_needlePos, g_levels[0].path[1]), "needle did not return to the previous path point");

    // Verify that two stitches can be undone one at a time, including a later spool.
    loadLevel(0);
    g_score = 0;
    g_progress = 1;
    g_combo = 0;
    g_comboTimer = 0.0f;
    g_spoolsGot[0] = g_spoolsGot[1] = g_spoolsGot[2] = false;
    g_stitchScores.clear();

    recordUndoSnapshot(); // Before stitch one.
    g_progress = 2;
    g_score = 11;
    g_combo = 1;
    g_comboTimer = 1.2f;
    g_stitchScores = {11};

    recordUndoSnapshot(); // Before stitch two.
    g_progress = 3;
    g_score = 23;
    g_combo = 2;
    g_stitchScores = {11, 12};
    g_score += 250;
    g_spoolsGot[0] = true;
    g_spoolMsgTimer = 1.0f;
    g_spoolMsgValue = 250;

    undoStitch();
    ok &= expect(g_progress == 2 && g_score == 11 && g_combo == 1, "first undo did not restore the pre-second-stitch state");
    ok &= expect(!g_spoolsGot[0] && g_stitchScores == vector<int>({11}), "first undo did not restore spool/stitch state");

    undoStitch();
    ok &= expect(g_progress == 1 && g_score == 0 && g_combo == 0, "second undo did not restore the initial state");
    ok &= expect(!g_spoolsGot[0] && g_stitchScores.empty() && g_undoHistory.empty(), "second undo left stale state");

    const int unchangedScore = g_score;
    undoStitch();
    ok &= expect(g_score == unchangedScore && g_progress == 1, "undo at the first path point should be a no-op");

    if (!ok) return 1;
    std::cout << "UNDO_STATE_TEST_PASS\n";
    return 0;
}
