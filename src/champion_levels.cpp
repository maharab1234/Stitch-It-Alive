/*
 * STITCH IT ALIVE!
 * The five championship designs. Each one is a single connected stitching line,
 * and each level has more turns and inner detail than the one before.
 * The original practice designs remain in levels.cpp.
 */

#include "kantha_common.h"

namespace {

const float STEP = 0.16f; // Distance between stitch points.

// Pen that continues the current line with evenly spaced points.
struct Pen {
    vector<glm::vec2> p;
    explicit Pen(float x, float y) { p.push_back({x, y}); }
    void add(const vector<glm::vec2>& curve) {
        for (const glm::vec2& v : curve) {
            float d = glm::length(v - p.back());
            if (d < STEP) continue;
            int n = (int)ceilf(d / (STEP * 1.25f));
            glm::vec2 from = p.back();
            for (int k = 1; k <= n; ++k) p.push_back(glm::mix(from, v, k / (float)n));
        }
    }
    void line(float x, float y) { add({{x, y}}); }
    void curve(float cx, float cy, float x, float y) { add(quadBezier(p.back(), {cx, cy}, {x, y}, 80)); }
    // Full or partial ellipse, starting at angle a0.
    void oval(float cx, float cy, float rx, float ry, float a0, float sweep) {
        vector<glm::vec2> v;
        for (int i = 0; i <= 160; ++i) {
            float a = a0 + sweep * i / 160.0f;
            v.push_back({cx + rx * cosf(a), cy + ry * sinf(a)});
        }
        add(v);
    }
};

// Flower head: six scalloped petals around a round centre.
void flowerHead(Pen& pen, float cx, float cy, float r) {
    vector<glm::vec2> v;
    for (int i = 0; i <= 240; ++i) {
        float a = -PI * 0.5f + 2.0f * PI * i / 240.0f;
        float k = r * (0.68f + 0.32f * fabsf(sinf(3.0f * (a + PI * 0.5f))));
        v.push_back({cx + k * cosf(a), cy + k * sinf(a)});
    }
    pen.add(v);
    pen.line(cx, cy - r * 0.36f);
    pen.oval(cx, cy, r * 0.36f, r * 0.36f, -PI * 0.5f, 2.0f * PI);
}

LevelDef make(const char* title, Rgb thread, AliveType alive, const char* hint,
              const Pen& pen, glm::vec2 s0, glm::vec2 s1, glm::vec2 s2) {
    LevelDef L;
    L.title = title;
    L.thread = thread;
    L.alive = alive;
    L.hint = hint;
    L.path = pen.p;
    L.spools = {s0, s1, s2};
    return L;
}

// Spool beside the path, a little off the line, at a fraction of its length.
glm::vec2 beside(const Pen& pen, float fraction) {
    size_t i = (size_t)(fraction * (pen.p.size() - 2));
    glm::vec2 d = glm::normalize(pen.p[i + 1] - pen.p[i]);
    glm::vec2 s = pen.p[i] + glm::vec2(-d.y, d.x) * 0.48f;
    return {clampf(s.x, -5.4f, 5.4f), clampf(s.y, -2.6f, 2.35f)};
}

LevelDef finish(const char* title, Rgb thread, AliveType alive, const char* hint, const Pen& pen) {
    return make(title, thread, alive, hint, pen, beside(pen, 0.18f), beside(pen, 0.52f), beside(pen, 0.83f));
}

} // namespace

float defaultTimeLimit(int level) {
    // Seconds per turn. Change these values to tune the championship.
    static const float LIMIT[5] = {45.0f, 55.0f, 70.0f, 75.0f, 110.0f};
    return LIMIT[max(0, min(level, 4))];
}

vector<LevelDef> buildChampionshipLevels() {
    vector<LevelDef> levels;

    { // 1. Flower: stem, two leaves, petals, and centre.
        Pen p(-2.6f, -2.3f);
        p.curve(-1.9f, -1.9f, -1.2f, -1.65f);
        p.curve(-2.6f, -1.6f, -2.5f, -0.6f);
        p.curve(-1.3f, -0.7f, -1.2f, -1.65f);
        p.curve(-0.3f, -1.4f, 0.0f, -0.95f);
        p.curve(0.5f, -1.9f, 1.8f, -1.8f);
        p.curve(1.3f, -0.7f, 0.0f, -0.95f);
        p.line(0.0f, -0.48f);
        flowerHead(p, 0.0f, 0.75f, 1.55f);
        levels.push_back(finish("FLOWER", {198, 45, 40}, ALIVE_FLOWER,
                                "STEM, TWO LEAVES, PETALS, THEN THE CENTRE.", p));
    }
    { // 2. Fish: body, fins, tail, eye, gill, and scale rows.
        Pen p(3.4f, 0.0f);
        p.curve(2.5f, 1.3f, 0.9f, 1.4f);
        p.curve(0.2f, 2.5f, -0.9f, 1.25f);
        p.curve(-1.8f, 0.9f, -2.3f, 0.3f);
        p.curve(-3.1f, 0.8f, -4.4f, 1.6f);
        p.curve(-3.4f, 0.0f, -4.4f, -1.6f);
        p.curve(-3.1f, -0.8f, -2.3f, -0.3f);
        p.curve(-1.6f, -1.1f, -0.7f, -1.3f);
        p.curve(-0.2f, -2.4f, 0.9f, -1.35f);
        p.curve(2.5f, -1.2f, 3.4f, 0.0f);
        p.line(2.75f, 0.3f);
        p.oval(2.45f, 0.3f, 0.3f, 0.3f, 0.0f, 2.0f * PI);
        p.line(1.8f, 0.9f);
        p.curve(1.0f, 0.0f, 1.8f, -0.9f);
        p.curve(0.7f, -1.0f, 0.7f, -0.45f);
        p.curve(1.5f, -0.1f, 0.6f, 0.35f);
        p.curve(1.3f, 0.8f, 0.1f, 0.8f);
        p.curve(-0.8f, 0.4f, 0.0f, 0.0f);
        p.curve(-0.9f, -0.4f, -0.1f, -0.8f);
        p.curve(-1.6f, -0.6f, -2.0f, 0.0f);
        levels.push_back(finish("FISH", {0, 120, 140}, ALIVE_FISH,
                                "BODY, FINS AND TAIL, THEN EYE, GILL AND SCALES.", p));
    }
    { // 3. Butterfly: four wings, each with an inner motif, and antennae.
        Pen p(0.0f, 0.2f);
        for (int s = 1; s >= -1; s -= 2) {
            float x = (float)s;
            p.curve(1.0f * x, 3.0f, 3.6f * x, 2.2f);   // Upper wing.
            p.curve(4.6f * x, 0.3f, 2.2f * x, 0.1f);
            p.oval(2.2f * x, 1.05f, 0.85f * x, 0.6f, -PI * 0.5f, 2.0f * PI);
            p.line(0.0f, 0.0f);
            p.curve(2.6f * x, -0.1f, 2.9f * x, -1.3f); // Lower wing.
            p.curve(2.5f * x, -3.0f, 1.0f * x, -2.1f);
            p.oval(1.55f * x, -1.35f, 0.55f, 0.5f, s > 0 ? -PI * 0.7f : -PI * 0.3f, 2.0f * PI * x);
            p.line(0.0f, -0.4f);
            p.line(0.0f, 0.2f);
        }
        p.line(0.0f, 0.9f);
        p.curve(-0.2f, 1.9f, -0.9f, 2.3f);
        p.curve(-0.2f, 1.9f, 0.0f, 0.9f);
        p.curve(0.2f, 1.9f, 0.9f, 2.3f);
        levels.push_back(finish("BUTTERFLY", {150, 40, 140}, ALIVE_BUTTERFLY,
                                "FOUR WINGS, THEIR INNER RINGS, THEN THE ANTENNAE.", p));
    }
    { // 4. Bird: head, crest, beak, body, scalloped wing, and tail feathers.
        Pen p(-2.0f, -0.1f);
        p.curve(-0.8f, 1.0f, 0.9f, 0.7f);
        p.curve(1.1f, 2.0f, 2.2f, 1.9f);
        p.curve(1.8f, 2.4f, 1.6f, 2.35f);   // Crest.
        p.curve(2.3f, 2.4f, 2.5f, 1.85f);
        p.curve(3.1f, 1.7f, 3.0f, 1.35f);
        p.line(4.2f, 1.05f);                // Beak.
        p.line(3.0f, 0.75f);
        p.curve(3.1f, -1.0f, 1.4f, -1.7f);
        p.curve(-0.6f, -2.2f, -2.0f, -0.9f);
        p.line(-2.0f, -0.1f);
        p.curve(0.0f, 0.7f, 2.0f, -0.1f);   // Wing with feather scallops.
        p.curve(1.9f, -1.0f, 1.1f, -0.8f);
        p.curve(0.8f, -1.6f, 0.2f, -0.9f);
        p.curve(-0.3f, -1.6f, -0.8f, -0.8f);
        p.curve(-1.4f, -1.2f, -2.0f, -0.1f);
        p.curve(-3.0f, 0.8f, -4.6f, 1.5f);  // Three tail feathers.
        p.curve(-3.9f, 0.3f, -2.2f, -0.35f);
        p.curve(-3.4f, 0.0f, -4.9f, -0.2f);
        p.curve(-3.7f, -0.9f, -2.2f, -0.65f);
        p.curve(-3.4f, -1.2f, -4.3f, -2.1f);
        p.curve(-2.6f, -2.0f, -1.9f, -0.9f);
        p.line(-1.0f, -0.1f);
        p.curve(0.0f, 0.2f, 0.9f, -0.3f);
        p.line(2.3f, 1.25f);
        p.oval(2.3f, 1.4f, 0.17f, 0.17f, -PI * 0.5f, 2.0f * PI); // Eye.
        levels.push_back(finish("BIRD", {30, 90, 190}, ALIVE_BIRD,
                                "HEAD AND BODY, WING FEATHERS, THEN THE TAIL.", p));
    }
    { // 5. Nakshi Kantha: border, flower, leaves, heart, fish, and bird.
        Pen p(-5.3f, -2.25f);
        for (int i = 0; i < 9; ++i) { // Scalloped bottom border.
            float x = -5.3f + i * 10.6f / 9.0f;
            p.curve(x + 0.59f, -1.6f, x + 10.6f / 9.0f, -2.25f);
        }
        p.curve(5.5f, -1.2f, 4.6f, -0.9f);
        p.curve(3.8f, 0.1f, 2.6f, -0.6f);    // Fish.
        p.line(1.8f, 0.0f);
        p.line(1.8f, -1.2f);
        p.line(2.6f, -0.6f);
        p.curve(3.8f, -1.5f, 4.6f, -0.9f);
        p.curve(5.6f, 0.2f, 4.7f, 0.9f);     // Bird.
        p.line(5.4f, 1.3f);
        p.curve(4.7f, 2.3f, 3.9f, 1.6f);
        p.curve(2.9f, 2.4f, 1.9f, 2.0f);
        p.curve(2.5f, 0.7f, 4.7f, 0.9f);
        p.curve(3.5f, 1.9f, 2.8f, 1.4f);
        p.curve(2.0f, 0.5f, 0.0f, -0.9f);
        vector<glm::vec2> heart;             // Heart.
        for (int i = 0; i <= 120; ++i)
            heart.push_back(heartPt(PI + 2.0f * PI * i / 120.0f) * 0.11f + glm::vec2(0.0f, 0.97f));
        p.add(heart);
        p.curve(-0.6f, -1.7f, -1.7f, -1.1f); // Leaf.
        p.curve(-1.0f, -0.3f, 0.0f, -0.9f);
        p.curve(-1.5f, -1.6f, -3.3f, -1.0f);
        p.line(-3.3f, -0.73f);
        flowerHead(p, -3.3f, 0.55f, 1.55f);
        p.line(-3.3f, 1.45f);
        p.curve(-2.6f, 2.6f, -1.2f, 2.0f);   // Vine with a second leaf.
        p.curve(-1.6f, 1.3f, -2.3f, 2.2f);
        p.curve(-3.8f, 2.7f, -5.2f, 2.1f);
        levels.push_back(finish("NAKSHI KANTHA", {150, 35, 60}, ALIVE_KANTHA,
                                "BORDER, FISH, BIRD, HEART, LEAF AND FLOWER.", p));
    }
    return levels;
}
