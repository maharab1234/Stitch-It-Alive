/*
 * STITCH IT ALIVE!
 * Championship rule tests: turns, fresh boards, scoring, winners, and totals.
 */

#include "kantha_common.h"

#include <iostream>

namespace {
bool ok = true;
void expect(bool condition, const char* message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; ok = false; }
}

void playTurn(int progress, int score, int lives, float time) {
    beginTurn();
    g_progress = progress; g_score = score; g_lives = lives; g_levelTime = time;
    g_champ.stitchAccuracy.assign((size_t)max(0, progress - 1), 1.0f);
    champEndTurn();
}
} // namespace

int main() {
    g_levels = buildLevels();
    startChampionship();
    expect(g_levels.size() == 5 && g_screen == TURN_INTRO && g_champ.player == 0, "championship did not start");

    for (const LevelDef& L : g_levels) {
        expect(L.path.size() > 40 && L.spools.size() == 3, "level data missing");
        for (const glm::vec2& p : L.path)
            expect(fabsf(p.x) <= 5.6f && p.y >= -2.75f && p.y <= 2.45f, "path leaves the board");
    }

    // Level 1: Player 1 finishes, Player 2 starts from a clean board.
    int total = (int)g_levels[0].path.size();
    playTurn(total, 3000, 3, 20.0f);
    expect(g_champ.player == 1 && g_screen == TURN_INTRO, "turn did not pass to Player 2");
    expect(g_progress == 1 && g_score == 0 && g_lives == 3 && g_undoHistory.empty() && !g_spoolsGot[0],
           "Player 2 inherited Player 1 state");
    playTurn(total / 2, 1200, 2, 30.0f);
    expect(g_screen == LEVEL_RESULT && levelWinner() == 0, "Player 1 should win level 1");
    expect(g_champ.turn[0].completed && !g_champ.turn[1].completed, "completion flags wrong");
    expect(g_champ.turn[1].breakPenalty == 250 && g_champ.turn[1].timeBonus == 0, "penalty or time bonus wrong");
    expect(g_champ.levelsWon[0] == 1 && g_champ.levelsWon[1] == 0, "levels won wrong");
    int p1 = g_champ.total[0], p2 = g_champ.total[1];
    afterLevelResult();
    expect(g_screen == CELEBRATE, "winner artwork should activate");

    // Level 2: identical turns draw, so nothing comes alive.
    nextLevelOrFinal();
    expect(g_levelIndex == 1 && g_champ.player == 0, "did not advance to level 2");
    playTurn(20, 400, 3, 10.0f);
    playTurn(20, 400, 3, 10.0f);
    expect(levelWinner() == -1, "equal turns must draw");
    expect(g_champ.total[0] - p1 == g_champ.total[1] - p2, "totals did not accumulate equally");
    afterLevelResult();
    expect(g_screen == TURN_INTRO && g_levelIndex == 2, "a draw must not start a celebration");

    // Equal totals give an overall draw.
    g_champ.total[0] = g_champ.total[1] = 5000;
    expect(overallWinner() == -1, "equal totals must be an overall draw");
    g_levelIndex = 4;
    nextLevelOrFinal();
    expect(g_screen == FINAL_RESULT, "final screen missing after level 5");

    // Turns must also end through the real rules: clock, and last thread break.
    leaveChampionship();
    startChampionship();
    beginTurn();
    g_needleVel = glm::vec2(1.0f, 0.0f);
    g_levelTime = g_champ.timeLimit;
    champTrack(0.016f);
    expect(g_champ.player == 1 && g_screen == TURN_INTRO, "time up must end the turn");
    expect(!g_champ.turn[0].completed && g_champ.turn[0].timeBonus == 0, "time up result wrong");
    beginTurn();
    breakThread(); breakThread();
    expect(g_screen == PLAY && g_lives == 1, "two breaks must not end the turn");
    breakThread();
    expect(g_screen == LEVEL_RESULT && g_champ.turn[1].breaks == 3, "third break must end the turn");

    // Accuracy belongs to stitches: moving around afterwards changes nothing.
    startChampionship();
    beginTurn();
    g_needlePos = g_levels[0].path[1];
    g_needleVel = glm::vec2(1.0f, 0.0f);
    g_progress = 2;
    champTrack(0.016f);
    float before = champAccuracy();
    for (int i = 0; i < 100; ++i) champTrack(0.016f);
    expect(before > 0.9f && fabsf(champAccuracy() - before) < 1e-6f, "circling changed accuracy");

    leaveChampionship();
    expect(!g_champ.active && g_levels[3].title == "HEART", "practice levels were not restored");

    if (!ok) return 1;
    std::cout << "CHAMPIONSHIP_TEST_PASS\n";
    return 0;
}
