#ifndef KANTHA_GAME_TYPES_H
#define KANTHA_GAME_TYPES_H

#include "core_types.h"

// Texture, batching, level, and screen data types.

struct PxF { float r, g, b; };
struct SimpleRNG {
    unsigned int s;
    explicit SimpleRNG(unsigned int seed) : s(seed ? seed : 1) {}
    unsigned int next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float range(float lo, float hi) { return lo + (next() % 10000) / 10000.0f * (hi - lo); }
};


struct BVert { float x, y, r, g, b, a, u, v; };

enum AliveType { ALIVE_FLOWER, ALIVE_FISH, ALIVE_BUTTERFLY, ALIVE_HEART, ALIVE_BIRD, ALIVE_KANTHA };

struct LevelDef {
    string title;
    Rgb thread;
    AliveType alive;
    vector<glm::vec2> path;
    string hint;
    vector<glm::vec2> spools; // Optional; empty means "use SPOOL_TABLE".
};


enum Screen { MENU, HELP, PLAY, CELEBRATE, GAMEOVER, TURN_INTRO, LEVEL_RESULT, FINAL_RESULT };

// Everything measured during one championship turn.
struct TurnStats {
    bool completed = false;
    int progress = 1;           // Path points stitched.
    int total = 2;              // Path points in the design.
    float time = 0.0f;          // Seconds used.
    float accuracy = 0.0f;      // 0..1, time-weighted closeness to the line.
    int breaks = 0;
    int bestCombo = 0;
    int spools = 0;
    int stitchPoints = 0;       // Existing stitch + combo points (without spools).
    int completionBonus = 0, accuracyBonus = 0, timeBonus = 0, comboBonus = 0;
    int spoolBonus = 0, breakPenalty = 0, finalScore = 0;
};

struct Championship {
    bool active = false;
    bool paused = false;
    bool started = false;       // Clock starts with the player's first move.
    int player = 0;             // 0 = Player 1, 1 = Player 2.
    float timeLimit = 60.0f;    // Same for both players of a level.
    float accSum = 0.0f, accTime = 0.0f; // Samples since the last stitch.
    int lastProgress = 1;
    vector<float> stitchAccuracy;        // One value per stitched path point.
    float quitAsked = -10.0f;            // When ESC was first pressed between turns.
    int bestCombo = 0;
    TurnStats turn[2];
    int total[2] = {0, 0};
    int levelsWon[2] = {0, 0};
    vector<glm::ivec2> history; // Final scores of each finished level.
};

// State restored when the most recent stitch is undone.
struct StitchSnapshot {
    int progress = 0;
    int score = 0;
    int combo = 0;
    float comboTimer = 0.0f;
    bool spoolsGot[3] = {false, false, false};
    float spoolMsgTimer = 0.0f;
    glm::vec2 spoolMsgPos = glm::vec2(0.0f);
    int spoolMsgValue = 0;
    vector<int> stitchScores;
};


#endif // KANTHA_GAME_TYPES_H
