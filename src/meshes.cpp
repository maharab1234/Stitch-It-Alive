/*
 * STITCH IT ALIVE!
 * Procedural primitive meshes: cube, sphere, pyramid, plane, and cylinder.
 */

#include "kantha_common.h"

Mesh g_cube, g_sphere, g_pyramid, g_plane, g_cylinder;

Mesh makeCube() {
    MeshBuilder b;
    b.box(glm::vec3(0.0f), glm::vec3(0.5f));
    return b.finish();
}

// Latitude/longitude sphere. The extra duplicated seam column
// (segments + 1 vertices per ring) keeps UV interpolation continuous.
Mesh makeSphere(float radius, int segments, int rings) {
    MeshBuilder b;
    segments = max(3, segments);
    rings = max(2, rings);
    for (int r = 0; r <= rings; ++r) {
        float phi = PI * r / rings;
        for (int s = 0; s <= segments; ++s) {
            float theta = 2.0f * PI * s / segments;
            glm::vec3 n(sinf(phi) * cosf(theta), cosf(phi), sinf(phi) * sinf(theta));
            b.add(n * radius, n, {s / (float)segments, r / (float)rings});
        }
    }
    for (int r = 0; r < rings; ++r) {
        for (int s = 0; s < segments; ++s) {
            unsigned int a = (unsigned int)(r * (segments + 1) + s);
            unsigned int c = a + segments + 1;
            b.indices.push_back(a); b.indices.push_back(a + 1); b.indices.push_back(c);
            b.indices.push_back(a + 1); b.indices.push_back(c + 1); b.indices.push_back(c);
        }
    }
    return b.finish();
}

Mesh makePyramid() {
    MeshBuilder b;
    glm::vec3 apex(0.0f, 0.0f, 0.65f);
    glm::vec3 p[4] = {{-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f},
                      {0.5f, 0.5f, -0.5f}, {-0.5f, 0.5f, -0.5f}};
    for (int i = 0; i < 4; ++i) {
        glm::vec3 a = p[i], c = p[(i + 1) % 4];
        glm::vec3 n = glm::normalize(glm::cross(c - a, apex - a));
        b.tri({a, n, {0, 0}}, {c, n, {1, 0}}, {apex, n, {0.5f, 1}});
    }
    glm::vec3 down(0, 0, -1);
    b.quad({p[0], down, {0, 0}}, {p[3], down, {0, 1}},
           {p[2], down, {1, 1}}, {p[1], down, {1, 0}});
    return b.finish();
}

// Single quad facing +Z. Its UVs span (rx, ry), so the repeating cloth
// texture tiles instead of stretching across large stages.
Mesh makePlane(float rx, float ry) {
    MeshBuilder b;
    glm::vec3 n(0, 0, 1);
    b.quad({{-rx, -ry, 0}, n, {0, 0}}, {{rx, -ry, 0}, n, {rx, 0}},
           {{rx, ry, 0}, n, {rx, ry}}, {{-rx, ry, 0}, n, {0, ry}});
    return b.finish();
}

// Closed cylinder along the Y axis: side quads wrap around the axis and
// each cap is a triangle fan from the centre point on that axis.
Mesh makeCylinder(int segments) {
    MeshBuilder b;
    segments = max(3, segments);
    for (int i = 0; i < segments; ++i) {
        float a0 = 2.0f * PI * i / segments, a1 = 2.0f * PI * (i + 1) / segments;
        glm::vec3 n0(cosf(a0), 0, sinf(a0)), n1(cosf(a1), 0, sinf(a1));
        glm::vec3 b0 = n0 * 0.5f, b1 = n1 * 0.5f;
        b.quad({{b0.x, -0.5f, b0.z}, n0, {i / (float)segments, 0}},
               {{b1.x, -0.5f, b1.z}, n1, {(i + 1) / (float)segments, 0}},
               {{b1.x, 0.5f, b1.z}, n1, {(i + 1) / (float)segments, 1}},
               {{b0.x, 0.5f, b0.z}, n0, {i / (float)segments, 1}});
        glm::vec3 up(0, 1, 0), down(0, -1, 0);
        b.tri({{0, 0.5f, 0}, up, {0.5f, 0.5f}}, {{b0.x, 0.5f, b0.z}, up, {0, 0}},
              {{b1.x, 0.5f, b1.z}, up, {1, 0}});
        b.tri({{0, -0.5f, 0}, down, {0.5f, 0.5f}}, {{b1.x, -0.5f, b1.z}, down, {1, 0}},
              {{b0.x, -0.5f, b0.z}, down, {0, 0}});
    }
    return b.finish();
}
