/*
 * STITCH IT ALIVE!
 * Creature celebration scenes: flapping butterfly, beating heart, and bird.
 */

#include "kantha_common.h"

// Creature celebrations, like the nature scenes, are driven only by
// elapsed time t: hover, flap, and beat frequencies stay in sync even
// when the frame rate changes.
void drawAliveButterfly(float t) {
    if (!g_lit.ID) return;
    glm::mat4 M = g_sceneXform;
    if (g_sceneDecor) {
        drawSceneGround();
        drawBlobShadow(0.0f, 0.0f, 2.2f, 2.2f);
    }
    float hover = 1.85f + 0.22f * sinf(t * 2.4f);
    glm::mat4 bodyM = M * Tm(0.0f, hover, 0.0f) * Rym(0.25f * sinf(t * 1.1f)) * Rxm(-0.20f);
    // Segmented body and antennae.
    drawShape(g_cylinder, bodyM, glm::vec3(0), 0, {0.14f, 1.15f, 0.14f}, {0.20f, 0.14f, 0.28f});
    drawShape(g_sphere, bodyM, {0, 0.62f, 0}, 0, glm::vec3(0.12f), {0.16f, 0.12f, 0.22f});
    drawShape(g_cylinder, bodyM * Rzm(0.45f), {-0.16f, 0.82f, 0}, 0, {0.025f, 0.45f, 0.025f}, {0.15f, 0.11f, 0.18f});
    drawShape(g_cylinder, bodyM * Rzm(-0.45f), {0.16f, 0.82f, 0}, 0, {0.025f, 0.45f, 0.025f}, {0.15f, 0.11f, 0.18f});

    // Four wings flap symmetrically about the body.
    float flap = 0.35f + 0.75f * sinf(t * 7.0f);
    for (int side = -1; side <= 1; side += 2) {
        glm::mat4 wing = bodyM * Rzm(side * flap);
        glm::vec3 upper = (side < 0) ? glm::vec3(0.28f, 0.30f, 0.05f) : glm::vec3(0.18f, 0.36f, 0.32f);
        glm::vec3 lower = (side < 0) ? glm::vec3(0.18f, 0.65f, 0.28f) : glm::vec3(0.28f, 0.22f, 0.08f);
        drawShape(g_sphere, wing, {side * 0.68f, 0.28f, 0}, 0, {0.85f, 0.62f, 0.09f}, upper);
        drawShape(g_sphere, wing, {side * 0.52f, -0.36f, 0}, 0, {0.60f, 0.48f, 0.08f}, lower);
        drawShape(g_sphere, wing, {side * 0.92f, 0.40f, 0.03f}, 0, glm::vec3(0.12f), {1.0f, 0.90f, 0.42f});
    }
    if (g_sceneDecor) drawCelebrationParticles(t);
}

void drawAliveHeart(float t) {
    if (!g_lit.ID) return;
    glm::mat4 M = g_sceneXform;
    if (g_sceneDecor) {
        drawSceneGround();
        drawBlobShadow(0.0f, 0.0f, 2.4f, 1.8f);
    }
    // Double-beat pulse: two Gaussian bumps per cycle (a strong beat
    // followed by a weaker one) scale the whole heart smoothly.
    float beat = fmodf(t * 1.2f, 1.0f);
    float pulse = 1.0f + 0.10f * expf(-powf((beat - 0.18f) * 9.0f, 2.0f))
                        + 0.06f * expf(-powf((beat - 0.42f) * 9.0f, 2.0f));
    glm::mat4 heart = M * Tm(0, 1.85f + 0.08f * sinf(t * 1.8f), 0)
                        * Rym(0.20f * sinf(t * 0.9f)) * Sm(pulse);
    glm::vec3 red(0.90f, 0.18f, 0.30f);
    drawShape(g_sphere, heart, {-0.55f, 0.35f, 0}, 0, {0.85f, 0.85f, 0.55f}, red);
    drawShape(g_sphere, heart, {0.55f, 0.35f, 0}, 0, {0.85f, 0.85f, 0.55f}, red);
    drawShape(g_pyramid, heart, {0, -0.62f, 0}, PI, {1.85f, 1.30f, 0.55f}, red);
    drawShape(g_sphere, heart, {-0.58f, 0.55f, 0.45f}, 0, {0.22f, 0.14f, 0.10f}, {1.0f, 0.78f, 0.80f});
    if (g_sceneDecor) drawCelebrationParticles(t);
}

void drawAliveBird(float t) {
    if (!g_lit.ID) return;
    glm::mat4 M = g_sceneXform;
    if (g_sceneDecor) {
        drawSceneGround();
        drawBlobShadow(0.0f, 0.0f, 2.2f, 1.6f);
    }
    float bob = 0.14f * sinf(t * 2.0f);
    glm::mat4 bird = M * Tm(0.45f * sinf(t * 0.8f), 1.45f + bob, 0)
                       * Rym(0.30f * sinf(t * 0.8f));
    glm::vec3 teal(0.10f, 0.52f, 0.60f), gold(0.95f, 0.74f, 0.28f);
    drawShape(g_sphere, bird, glm::vec3(0), 0, {0.92f, 0.58f, 0.52f}, teal);
    drawShape(g_sphere, bird, {0.78f, 0.44f, 0}, 0, glm::vec3(0.38f), teal);
    drawShape(g_pyramid, bird, {1.22f, 0.36f, 0}, -PI * 0.5f, {0.28f, 0.28f, 0.22f}, gold);
    drawShape(g_sphere, bird, {0.92f, 0.52f, 0.28f}, 0, glm::vec3(0.07f), {0.08f, 0.07f, 0.07f});
    drawShape(g_sphere, bird, {0.92f, 0.52f, -0.28f}, 0, glm::vec3(0.07f), {0.08f, 0.07f, 0.07f});
    // Wings flap up and down on both sides together; the tail pyramid
    // behind the body is drawn once below as a fanned gold feather.
    float flap = 0.55f * sinf(t * 6.0f);
    for (int side = -1; side <= 1; side += 2)
        drawShape(g_plane, bird * Rzm(side * flap) * Tm(-0.08f, 0.18f, side * 0.42f)
                  * Rxm(side * (PI * 0.5f - 0.25f)), glm::vec3(0), 0,
                  {0.72f, 0.55f, 1.0f}, {0.14f, 0.66f, 0.70f});
    drawShape(g_pyramid, bird, {-1.05f, 0.05f, 0}, PI * 0.5f, {0.65f, 0.28f, 0.35f}, gold);
    drawShape(g_cylinder, bird, {0, -0.62f, 0.16f}, 0, {0.05f, 0.45f, 0.05f}, gold);
    drawShape(g_cylinder, bird, {0, -0.62f, -0.16f}, 0, {0.05f, 0.45f, 0.05f}, gold);
    if (g_sceneDecor) drawCelebrationParticles(t);
}
