/*
 * STITCH IT ALIVE!
 * Batched two-dimensional vertices and OpenGL drawing submission.
 */

#include "kantha_common.h"

vector<BVert> g_batch;
GLuint g_bVAO = 0, g_bVBO = 0;

void initBatch() {
    glGenVertexArrays(1, &g_bVAO);
    glGenBuffers(1, &g_bVBO);
    glBindVertexArray(g_bVAO);
    glBindBuffer(GL_ARRAY_BUFFER, g_bVBO);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(BVert), (void*)offsetof(BVert, x));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(BVert), (void*)offsetof(BVert, r));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(BVert), (void*)offsetof(BVert, u));
    glBindVertexArray(0);
}

void bVert(const glm::vec2& p, const glm::vec4& c, const glm::vec2& uv) {
    g_batch.push_back({p.x, p.y, c.r, c.g, c.b, c.a, uv.x, uv.y});
}
void bTri(const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec4& col) {
    bVert(a, col, {0, 0}); bVert(b, col, {0, 0}); bVert(c, col, {0, 0});
}
void bQuad(const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const glm::vec4& col) {
    bTri(a, b, c, col); bTri(a, c, d, col);
}
void bQuadUV(const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d,
                    const glm::vec2& ua, const glm::vec2& ub, const glm::vec2& uc, const glm::vec2& ud,
                    const glm::vec4& col) {
    bVert(a, col, ua); bVert(b, col, ub); bVert(c, col, uc);
    bVert(a, col, ua); bVert(c, col, uc); bVert(d, col, ud);
}
// Draw a rectangle from its center and half extents
void bRectC(const glm::vec2& center, const glm::vec2& half, const glm::vec4& col) {
    bQuad({center.x - half.x, center.y - half.y}, {center.x + half.x, center.y - half.y},
          {center.x + half.x, center.y + half.y}, {center.x - half.x, center.y + half.y}, col);
}
// Draw a thick line segment as a quad
void bLine(const glm::vec2& a, const glm::vec2& b, float width, const glm::vec4& col) {
    glm::vec2 d = b - a;
    float l = glm::length(d);
    if (l < 1e-6f) return;
    glm::vec2 perp(-d.y / l, d.x / l);
    glm::vec2 o = perp * (width * 0.5f);
    bQuad(a - o, a + o, b + o, b - o, col);
}
void bDisc(const glm::vec2& c, float r, const glm::vec4& col, int seg) {
    for (int i = 0; i < seg; ++i) {
        float a0 = 2.0f * PI * i / seg, a1 = 2.0f * PI * (i + 1) / seg;
        bTri(c, c + glm::vec2(cosf(a0) * r, sinf(a0) * r), c + glm::vec2(cosf(a1) * r, sinf(a1) * r), col);
    }
}
glm::vec2 ellipsePt(const glm::vec2& c, float rx, float ry, float rot, float a) {
    glm::vec2 e(cosf(a) * rx, sinf(a) * ry);
    float cr = cosf(rot), sr = sinf(rot);
    return c + glm::vec2(e.x * cr - e.y * sr, e.x * sr + e.y * cr);
}
void bEllipse(const glm::vec2& c, float rx, float ry, float rot, const glm::vec4& col, int seg) {
    for (int i = 0; i < seg; ++i) {
        float a0 = 2.0f * PI * i / seg, a1 = 2.0f * PI * (i + 1) / seg;
        bTri(c, ellipsePt(c, rx, ry, rot, a0), ellipsePt(c, rx, ry, rot, a1), col);
    }
}
void bEllipseRing(const glm::vec2& c, float rx, float ry, float rot, float width,
                         const glm::vec4& col, int seg) {
    float irx = max(0.01f, rx - width), iry = max(0.01f, ry - width);
    for (int i = 0; i < seg; ++i) {
        float a0 = 2.0f * PI * i / seg, a1 = 2.0f * PI * (i + 1) / seg;
        glm::vec2 o0 = ellipsePt(c, rx, ry, rot, a0), o1 = ellipsePt(c, rx, ry, rot, a1);
        glm::vec2 i0 = ellipsePt(c, irx, iry, rot, a0), i1 = ellipsePt(c, irx, iry, rot, a1);
        bQuad(o0, o1, i1, i0, col);
    }
}
void bRing(const glm::vec2& c, float r, float width, const glm::vec4& col, int seg) {
    bEllipseRing(c, r, r, 0.0f, width, col, seg);
}
void bRectOutline(const glm::vec2& mn, const glm::vec2& mx, float width, const glm::vec4& col) {
    bLine({mn.x, mn.y}, {mx.x, mn.y}, width, col);
    bLine({mx.x, mn.y}, {mx.x, mx.y}, width, col);
    bLine({mx.x, mx.y}, {mn.x, mx.y}, width, col);
    bLine({mn.x, mx.y}, {mn.x, mn.y}, width, col);
}

glm::mat4 ortho2D() {
    return glm::ortho(-WORLD_W * 0.5f, WORLD_W * 0.5f, -WORLD_H * 0.5f, WORLD_H * 0.5f, -1.0f, 1.0f);
}

void flushBatch(const glm::mat4& mvp, bool useTex, GLuint tex, GLenum mode) {
    if (g_batch.empty()) return;
    g_simple.use();
    g_simple.setMat4("uMVP", mvp);
    g_simple.setBool("uUseTexture", useTex);
    if (useTex) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        g_simple.setInt("uTexture", 0);
    }
    glBindVertexArray(g_bVAO);
    glBindBuffer(GL_ARRAY_BUFFER, g_bVBO);
    glBufferData(GL_ARRAY_BUFFER, g_batch.size() * sizeof(BVert), g_batch.data(), GL_STREAM_DRAW);
    glDrawArrays(mode, 0, (GLsizei)g_batch.size());
    glBindVertexArray(0);
    g_batch.clear();
}
