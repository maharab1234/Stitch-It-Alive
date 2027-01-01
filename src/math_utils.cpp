/*
 * STITCH IT ALIVE!
 * Colour, scalar, and transformation matrix helpers.
 */

#include "kantha_common.h"

float clampf(float v, float lo, float hi) { return max(lo, min(hi, v)); }

// Colour helpers convert 0-255 palette values into OpenGL's 0-1 range.
glm::vec4 col(Rgb c, float a) {
    return glm::vec4(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, a);
}

glm::vec4 col(int r, int g, int b, float a) {
    return glm::vec4(r / 255.0f, g / 255.0f, b / 255.0f, a);
}

// Linear colour interpolation. Clamping t lets animation code pass
// slightly overshooting values without changing the result unexpectedly.
glm::vec4 mixCol(glm::vec4 a, glm::vec4 b, float t) {
    t = clampf(t, 0.0f, 1.0f);
    return a + (b - a) * t;
}

// Cubic smoothstep: eases in and out so transitions start and end gently.
float smoothstepf(float x) {
    x = clampf(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

// Short matrix builders keep the scene code readable: Tm/Rxm/Rym/Rzm/Sm
// compose translation, rotation, and scale into each model matrix.
glm::mat4 Tm(float x, float y, float z) { return glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z)); }
glm::mat4 Tm3(const glm::vec3& p) { return glm::translate(glm::mat4(1.0f), p); }
glm::mat4 Rxm(float a) { return glm::rotate(glm::mat4(1.0f), a, glm::vec3(1, 0, 0)); }
glm::mat4 Rym(float a) { return glm::rotate(glm::mat4(1.0f), a, glm::vec3(0, 1, 0)); }
glm::mat4 Rzm(float a) { return glm::rotate(glm::mat4(1.0f), a, glm::vec3(0, 0, 1)); }
glm::mat4 Sm(float x, float y, float z) { return glm::scale(glm::mat4(1.0f), glm::vec3(x, y, z)); }
glm::mat4 Sm(float s) { return glm::scale(glm::mat4(1.0f), glm::vec3(s)); }
