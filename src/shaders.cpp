/*
 * STITCH IT ALIVE!
 * GLSL sources for the lit 3D shader and the 2D batch shader, plus wrappers.
 */

#include "kantha_common.h"

Shader g_lit, g_simple;

// Lit 3D shader: a Blinn-Phong model (ambient + diffuse + specular).
// The per-draw toggles in drawLit let the 1/2/3 lighting keys switch
// each term on or off without recompiling the program.
const char* LIT_VERT = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
uniform mat4 uModel, uView, uProj;
out vec3 vNormal, vWorldPos;
out vec2 vUV;
void main() {
    vec4 world = uModel * vec4(aPos, 1.0);
    vWorldPos = world.xyz;
    // Inverse-transpose keeps normals correct under non-uniform scale.
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
    vUV = aUV;
    gl_Position = uProj * uView * world;
}
)";

const char* LIT_FRAG = R"(
#version 330 core
in vec3 vNormal, vWorldPos;
in vec2 vUV;
uniform vec3 uTint, uLightPos, uViewPos;
uniform float uSpecular, uAlpha;
uniform bool uUseTexture, uAmbientOn, uDiffuseOn, uSpecularOn;
uniform sampler2D uTex;
out vec4 FragColor;
void main() {
    vec3 base = uTint;
    if (uUseTexture) base *= texture(uTex, vUV).rgb;
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightPos - vWorldPos);
    vec3 V = normalize(uViewPos - vWorldPos);
    vec3 H = normalize(L + V);
    vec3 ambient = 0.34 * base;
    float diff = max(dot(N, L), 0.0);
    vec3 diffuse = diff * base * 0.82;
    float spec = pow(max(dot(N, H), 0.0), 32.0) * uSpecular;
    vec3 specular = vec3(1.0, 0.96, 0.88) * spec;
    vec3 result = vec3(0.0);
    if (uAmbientOn) result += ambient; else result += 0.12 * base;
    if (uDiffuseOn) result += diffuse;
    if (uSpecularOn) result += specular;
    FragColor = vec4(result, uAlpha);
}
)";

// Flat 2D shader used by the batched drawing code; colour and UVs are
// packed per vertex by the batcher, so this program needs no lighting.
const char* SIMPLE_VERT = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec4 aColor;
layout(location = 2) in vec2 aUV;
uniform mat4 uMVP;
out vec4 vColor;
out vec2 vUV;
void main() {
    vColor = aColor;
    vUV = aUV;
    gl_Position = uMVP * vec4(aPos, 0.0, 1.0);
}
)";

const char* SIMPLE_FRAG = R"(
#version 330 core
in vec4 vColor;
in vec2 vUV;
uniform bool uUseTexture;
uniform sampler2D uTexture;
out vec4 FragColor;
void main() {
    vec4 c = vColor;
    if (uUseTexture) c *= texture(uTexture, vUV);
    FragColor = c;
}
)";
