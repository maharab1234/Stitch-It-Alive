/*
 * STITCH IT ALIVE!
 * Nature celebration scenes: blooming flower, swimming fish, and the
 * five-scene Nakshi Kantha finale, plus shared sparkle particles.
 */

#include "kantha_common.h"

// Every animation in the celebration scenes is a pure function of the
// elapsed time t (sine waves and smoothstep), never accumulated state.
// That keeps each creature's pose stable regardless of frame rate.

// Shared sparkling thread motes drifting above the celebration stage.
void drawCelebrationParticles(float t) {
    if (!g_sceneDecor || !g_lit.ID) return;
    SimpleRNG rng(777);
    for (int i = 0; i < 34; ++i) {
        float a = rng.range(0.0f, 2.0f * PI) + t * rng.range(0.15f, 0.45f);
        float rad = rng.range(1.2f, 6.2f);
        float y = 0.35f + fmodf(t * rng.range(0.25f, 0.7f) + rng.range(0.0f, 4.0f), 3.6f);
        float s = 0.045f + 0.035f * sinf(t * 3.0f + i);
        glm::vec3 gold = (i % 3 == 0) ? glm::vec3(1.0f, 0.82f, 0.38f)
                                      : glm::vec3(0.95f, 0.45f, 0.52f);
        drawShape(g_sphere, g_sceneXform, {cosf(a) * rad, y, sinf(a) * rad},
                  0, glm::vec3(s), gold);
    }
}

void drawAliveFlower(float t) {
    if (!g_lit.ID) return;
    glm::mat4 M = g_sceneXform;
    if (g_sceneDecor) {
        drawSceneGround();
        drawBlobShadow(0.0f, 0.0f, 2.4f, 2.4f);
    }

    // Stem rises with a gentle sway; leaves open outward.
    float sway = 0.10f * sinf(t * 1.6f);
    glm::mat4 stem = M * Tm(0, 1.15f, 0) * Rzm(sway);
    drawShape(g_cylinder, stem, glm::vec3(0), 0, {0.11f, 2.3f, 0.11f}, {0.20f, 0.55f, 0.26f});
    drawShape(g_sphere, M * Tm(0, 1.35f, 0) * Rzm(sway), {-0.52f, 0, 0}, 0,
              {0.52f, 0.16f, 0.26f}, {0.26f, 0.62f, 0.30f});
    drawShape(g_sphere, M * Tm(0, 0.85f, 0) * Rzm(sway), {0.50f, 0, 0}, 0,
              {0.50f, 0.15f, 0.25f}, {0.30f, 0.68f, 0.32f});

    // Petals bloom out from the bud over roughly the first 2.2 seconds,
    // then stay open while the head keeps swaying and slowly turning.
    float bloom = 0.28f + 0.72f * smoothstepf(t / 2.2f);
    glm::vec3 center(sway * 2.0f, 2.30f + 0.06f * sinf(t * 2.0f), 0.0f);
    glm::mat4 head = M * Tm3(center) * Rxm(0.35f + 0.10f * sinf(t)) * Rzm(t * 0.25f);
    for (int i = 0; i < 7; ++i) {
        float a = 2.0f * PI * i / 7.0f;
        glm::vec3 pc(cosf(a) * 0.58f * bloom, sinf(a) * 0.58f * bloom, 0.0f);
        glm::vec3 sc(0.66f * bloom, 0.34f * bloom, 0.16f);
        drawShape(g_sphere, head, pc, a, sc,
                  (i % 2) ? glm::vec3(0.92f, 0.36f, 0.48f) : glm::vec3(0.98f, 0.50f, 0.58f));
    }
    drawShape(g_sphere, head, glm::vec3(0), 0, glm::vec3(0.30f), {1.0f, 0.80f, 0.26f});
    if (g_sceneDecor) drawCelebrationParticles(t);
}

void drawAliveFish(float t) {
    if (!g_lit.ID) return;
    glm::mat4 M = g_sceneXform;
    if (g_sceneDecor) {
        drawSceneGround();
        drawBlobShadow(0.0f, 0.0f, 2.8f, 1.5f);
    }
    float swim = 0.55f * sinf(t * 1.3f);
    glm::mat4 bodyM = M * Tm(swim, 1.35f + 0.16f * sinf(t * 2.2f), 0) * Rym(0.28f * sinf(t * 1.3f));
    drawShape(g_sphere, bodyM, glm::vec3(0), 0, {1.25f, 0.68f, 0.45f}, {0.96f, 0.54f, 0.22f});
    // Swinging tail built from two rotated pyramids.
    float tail = 0.40f * sinf(t * 4.0f);
    drawShape(g_pyramid, bodyM, {-1.38f, 0, 0}, tail, {0.72f, 0.62f, 0.22f}, {0.95f, 0.36f, 0.20f});
    drawShape(g_pyramid, bodyM, {-1.38f, 0, 0}, -tail, {0.72f, 0.62f, 0.22f}, {0.98f, 0.65f, 0.24f});
    // Dorsal and side fins.
    drawShape(g_pyramid, bodyM, {-0.10f, 0.62f, 0}, -0.25f, {0.42f, 0.55f, 0.14f}, {0.98f, 0.74f, 0.28f});
    drawShape(g_sphere, bodyM, {0.15f, -0.18f, 0.42f}, 0, {0.45f, 0.18f, 0.10f}, {0.98f, 0.72f, 0.30f});
    drawShape(g_sphere, bodyM, {0.15f, -0.18f, -0.42f}, 0, {0.45f, 0.18f, 0.10f}, {0.98f, 0.72f, 0.30f});
    // Eyes gazing forward.
    drawShape(g_sphere, bodyM, {0.78f, 0.16f, 0.30f}, 0, glm::vec3(0.12f), {0.98f, 0.98f, 0.94f});
    drawShape(g_sphere, bodyM, {0.84f, 0.16f, 0.34f}, 0, glm::vec3(0.06f), {0.10f, 0.08f, 0.08f});
    drawShape(g_sphere, bodyM, {0.78f, 0.16f, -0.30f}, 0, glm::vec3(0.12f), {0.98f, 0.98f, 0.94f});
    drawShape(g_sphere, bodyM, {0.84f, 0.16f, -0.34f}, 0, glm::vec3(0.06f), {0.10f, 0.08f, 0.08f});
    // Rising bubbles.
    for (int i = 0; i < 5; ++i) {
        float bt = fmodf(t * 0.7f + i * 0.8f, 3.0f);
        drawShape(g_sphere, M, {1.1f + 0.18f * i, 1.4f + bt, 0.25f * sinf(i)}, 0,
                  glm::vec3(0.09f + 0.02f * i), {0.78f, 0.94f, 1.0f});
    }
    if (g_sceneDecor) drawCelebrationParticles(t);
}

// Grand finale: all five animated designs stitched together on one quilt.
void drawAliveKantha(float t) {
    if (!g_lit.ID) return;
    glm::mat4 outer = g_sceneXform;
    if (g_sceneDecor) {
        drawSceneGround();
        drawBlobShadow(0.0f, 0.0f, 7.0f, 4.0f);
    }
    // Decorative frame posts around the combined tableau.
    for (int i = -1; i <= 1; i += 2)
        drawShape(g_cube, outer, {i * 7.2f, 0.35f, 0}, 0, {0.22f, 0.9f, 0.22f}, {0.48f, 0.20f, 0.16f});

    // Each nested scene draws into its own scaled copy of the shared
    // scene transform; decor is disabled so only one ground, shadow,
    // and particle set is drawn for the whole tableau.
    auto nested = [&](glm::mat4 placement, float scale, void (*scene)(float)) {
        glm::mat4 saved = g_sceneXform;
        g_sceneXform = saved * placement * Sm(scale);
        scene(t);
        g_sceneXform = saved;
    };
    bool decor = g_sceneDecor;
    g_sceneDecor = false;
    nested(Tm(-4.6f, 0.0f, -1.8f), 0.72f, drawAliveFlower);
    nested(Tm(0.0f, 0.0f, -1.8f), 0.80f, drawAliveFish);
    nested(Tm(4.6f, 0.0f, -1.8f), 0.72f, drawAliveButterfly);
    nested(Tm(-2.4f, 0.0f, 2.1f), 0.85f, drawAliveHeart);
    nested(Tm(2.6f, 0.0f, 2.1f), 0.75f, drawAliveBird);
    g_sceneDecor = decor;
    if (g_sceneDecor) drawCelebrationParticles(t);
}
