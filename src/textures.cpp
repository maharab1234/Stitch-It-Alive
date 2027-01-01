/*
 * STITCH IT ALIVE!
 * Procedural woven-cloth and noise textures uploaded to the GPU.
 */

#include "kantha_common.h"

GLuint g_texCloth = 0, g_texNoise = 0;

// Uploads tightly packed RGB float pixels as a repeat-wrapped texture
// with mipmaps, so the cloth does not shimmer when minified on screen.
GLuint uploadTexture(const vector<PxF>& px, int size) {
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_FLOAT, px.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

// Generated at startup, so the project needs no image asset files.
GLuint makeClothTexture() {
    const int N = 256;
    vector<PxF> px((size_t)N * N);
    SimpleRNG rng(1407);
    for (int y = 0; y < N; ++y) {
        for (int x = 0; x < N; ++x) {
            // Cross-hatched warp and weft threads over warm unbleached cotton.
            float warp = sinf(x * PI * 0.5f) * 0.035f;
            float weft = sinf(y * PI * 0.5f) * 0.035f;
            float grain = (rng.next() % 100) / 100.0f * 0.04f;
            float shade = 0.96f + warp + weft + grain;
            px[(size_t)y * N + x] = {shade, shade * 0.965f, shade * 0.895f};
        }
    }
    return uploadTexture(px, N);
}

// Deterministic warm-grey noise (fixed seed) used to break up flat
// colours on the 3D stage and celebration props.
GLuint makeNoiseTexture() {
    const int N = 128;
    vector<PxF> px((size_t)N * N);
    SimpleRNG rng(9021);
    for (int i = 0; i < N * N; ++i) {
        float v = 0.72f + (rng.next() % 1000) / 1000.0f * 0.28f;
        px[(size_t)i] = {v, v * 0.98f, v * 0.94f};
    }
    return uploadTexture(px, N);
}
