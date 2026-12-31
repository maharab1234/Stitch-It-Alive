#ifndef KANTHA_CORE_TYPES_H
#define KANTHA_CORE_TYPES_H

// Basic types, constants, palette, and mathematical declarations.

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

using namespace std;

inline const unsigned int SCR_W = 1280, SCR_H = 720;
inline const float PI = 3.14159265f;
inline const float WORLD_W = 12.8f, WORLD_H = 7.2f;

struct Rgb { int r, g, b; };
inline const Rgb PAL_CREAM{250, 240, 214};
inline const Rgb PAL_CRIMSON{146, 43, 51};
inline const Rgb PAL_INDIGO{38, 42, 102};
inline const Rgb PAL_TEAL{10, 110, 115};
inline const Rgb PAL_GOLD{232, 178, 74};
inline const Rgb PAL_LEAF{52, 140, 70};

// Math, colour, and transformation helpers (math_utils.cpp).
float clampf(float v, float lo, float hi);
glm::vec4 col(Rgb c, float a = 1.0f);
glm::vec4 col(int r, int g, int b, float a = 1.0f);
glm::vec4 mixCol(glm::vec4 a, glm::vec4 b, float t);
float smoothstepf(float x);
glm::mat4 Tm(float x, float y, float z);
glm::mat4 Tm3(const glm::vec3& p);
glm::mat4 Rxm(float a);
glm::mat4 Rym(float a);
glm::mat4 Rzm(float a);
glm::mat4 Sm(float x, float y, float z);
glm::mat4 Sm(float s);

#endif // KANTHA_CORE_TYPES_H
