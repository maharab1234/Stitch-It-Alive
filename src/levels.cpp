/*
 * STITCH IT ALIVE!
 * Stitch-path construction and the five level definitions.
 */

#include "kantha_common.h"

vector<glm::vec2> quadBezier(glm::vec2 p0, glm::vec2 p1, glm::vec2 p2, int n) {
    vector<glm::vec2> pts;
    for (int i = 0; i <= n; ++i) {
        float t = i / (float)n, u = 1.0f - t;
        pts.push_back(u * u * p0 + 2.0f * u * t * p1 + t * t * p2);
    }
    return pts;
}
void appendArc(vector<glm::vec2>& pts, glm::vec2 c, float r, float a0, float a1, int n) {
    for (int i = 1; i <= n; ++i) {
        float a = a0 + (a1 - a0) * i / (float)n;
        pts.push_back(c + glm::vec2(cosf(a) * r, sinf(a) * r));
    }
}

// Heart curve used by level 4 and its 3D celebration scene
glm::vec2 heartPt(float a) {
    return {16.0f * powf(sinf(a), 3.0f),
            13.0f * cosf(a) - 5.0f * cosf(2 * a) - 2.0f * cosf(3 * a) - cosf(4 * a)};
}

vector<LevelDef> buildLevels() {
    vector<LevelDef> levels;

    {   // Level 1: stem curve up, then circle around the flower head
        LevelDef L;
        L.title = "FLOWER";
        L.thread = {198, 45, 40};
        L.alive = ALIVE_FLOWER;
        L.hint = "Follow the stem, then stitch around the flower head.";
        L.path = quadBezier({-3.4f, -2.7f}, {-2.7f, -1.45f}, {-0.4f, -0.15f}, 20);
        appendArc(L.path, {-0.4f, 0.85f}, 1.0f, -PI * 0.5f, -PI * 0.5f + 2.0f * PI, 48);
        levels.push_back(L);
    }
    {   // Level 2: fish outline as a round ellipse
        LevelDef L;
        L.title = "FISH";
        L.thread = {0, 145, 135};
        L.alive = ALIVE_FISH;
        L.hint = "Stitch the fish outline along the curved path.";
        for (int i = 0; i < 72; ++i) {
            float a = 2.0f * PI * i / 72.0f;
            L.path.push_back({3.3f * cosf(a), 1.45f * sinf(a)});
        }
        L.path.push_back(L.path.front()); // Close the outline without a gap.
        levels.push_back(L);
    }
    {   // Level 3: butterfly wings (figure-eight curve)
        LevelDef L;
        L.title = "BUTTERFLY";
        L.thread = {168, 54, 158};
        L.alive = ALIVE_BUTTERFLY;
        L.hint = "Stitch the figure-eight path around the butterfly wings.";
        for (int i = 0; i < 96; ++i) {
            float a = 2.0f * PI * i / 96.0f;
            L.path.push_back({3.3f * cosf(a), 3.6f * sinf(a) * cosf(a)});
        }
        L.path.push_back(L.path.front()); // Close the outline without a gap.
        levels.push_back(L);
    }
    {   // Level 4: heart
        LevelDef L;
        L.title = "HEART";
        L.thread = {214, 40, 90};
        L.alive = ALIVE_HEART;
        L.hint = "Stitch the heart curve, including the pointed corners.";
        for (int i = 0; i <= 90; ++i)
            L.path.push_back(heartPt(2.0f * PI * i / 90.0f) * 0.17f + glm::vec2(0.0f, 0.2f));
        levels.push_back(L);
    }
    {   // Level 5: bird outline (corner points joined by short straight steps)
        LevelDef L;
        L.title = "BIRD";
        L.thread = {30, 100, 200};
        L.alive = ALIVE_BIRD;
        L.hint = "Stitch from the tail, around the head, and back to the start.";
        const glm::vec2 c[] = {{-4.0f, 0.9f}, {-2.2f, 0.2f}, {-0.8f, 0.7f}, {0.6f, 0.6f}, {1.2f, 1.6f},
                               {2.2f, 1.9f}, {2.9f, 1.4f}, {3.9f, 1.1f}, {2.9f, 0.7f}, {2.6f, -0.5f},
                               {1.4f, -1.6f}, {-0.4f, -1.8f}, {-1.8f, -1.0f}, {-3.9f, -0.6f}, {-4.0f, 0.9f}};
        L.path.push_back(c[0]);
        for (int i = 0; i < 14; ++i) {
            int n = (int)(glm::length(c[i + 1] - c[i]) / 0.2f) + 1;
            for (int k = 1; k <= n; ++k) L.path.push_back(glm::mix(c[i], c[i + 1], k / (float)n));
        }
        levels.push_back(L);
    }
    return levels;
}



extern const glm::vec2 SPOOL_TABLE[5][3] = {
    {{-2.65f, -1.05f}, {1.15f, 0.85f}, {-0.4f, 2.42f}},   // flower
    {{0.0f, 2.05f},   {3.9f, 0.0f},     {-2.15f, -1.70f}}, // fish
    {{2.35f, 2.45f},  {-2.35f, 2.45f},  {2.35f, -2.45f}},  // butterfly
    {{-3.35f, 0.88f},  {3.35f, 0.88f},   {-2.0f, -1.45f}},  // heart
    {{2.2f, 2.55f},   {-0.1f, 1.3f},    {0.4f, -2.4f}},    // bird
};

glm::vec2 spoolPos(int i) {
    int k = max(0, min(i, 2));
    if (g_levelIndex < (int)g_levels.size() && g_levels[(size_t)g_levelIndex].spools.size() == 3)
        return g_levels[(size_t)g_levelIndex].spools[(size_t)k];
    return SPOOL_TABLE[max(0, min(g_levelIndex, 4))][k];
}

