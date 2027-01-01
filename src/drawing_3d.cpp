/*
 * STITCH IT ALIVE!
 * Lit mesh drawing, the interactive 3D board, spools, lights, and shadows.
 */

#include "kantha_common.h"

// Draws one mesh with the lit shader. Every uniform is set here so a
// caller only supplies the model matrix, tint, texture, and shininess.
void drawLit(const Mesh& mesh, const glm::mat4& model, const glm::vec3& tint,
             GLuint tex, float specular) {
    if (!g_lit.ID) return;
    g_lit.use();
    g_lit.setMat4("uModel", model);
    g_lit.setMat4("uView", g_view);
    g_lit.setMat4("uProj", g_proj);
    g_lit.setVec3("uTint", tint);
    g_lit.setVec3("uLightPos", glm::vec3(4.5f, -3.0f, 7.5f));
    g_lit.setVec3("uViewPos", g_camPos);
    g_lit.setFloat("uSpecular", specular);
    g_lit.setFloat("uAlpha", 1.0f);
    g_lit.setBool("uUseTexture", tex != 0);
    g_lit.setBool("uAmbientOn", g_ambientOn);
    g_lit.setBool("uDiffuseOn", g_diffuseOn);
    g_lit.setBool("uSpecularOn", g_specularOn);
    if (tex) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        g_lit.setInt("uTex", 0);
    }
    mesh.draw();
}

// Convenience wrapper used by the animated scenes: composes
// parent * translate * rotateZ * scale, in that order, then draws lit.
void drawShape(const Mesh& shape, glm::mat4 parentTrans, glm::vec3 pos, float rotZ,
               glm::vec3 sc, glm::vec3 color) {
    glm::mat4 model = parentTrans * Tm3(pos) * Rzm(rotZ) * Sm(sc.x, sc.y, sc.z);
    drawLit(shape, model, color, 0);
}

// Soft contact shadow on the celebration ground (y = 0, XZ plane).
void drawBlobShadow(float x, float z, float sx, float sz) {
    glm::mat4 model = Tm(x, 0.006f, z) * Sm(sx, 0.006f, sz);
    g_lit.use();
    g_lit.setMat4("uModel", model);
    g_lit.setMat4("uView", g_view);
    g_lit.setMat4("uProj", g_proj);
    g_lit.setVec3("uTint", glm::vec3(0.14f, 0.10f, 0.09f));
    g_lit.setFloat("uAlpha", 0.28f);
    g_lit.setFloat("uSpecular", 0.0f);
    g_lit.setBool("uUseTexture", false);
    g_cylinder.draw();
    g_lit.setFloat("uAlpha", 1.0f);
}

// Fabric-covered stage under the animated celebration scenes.
void drawSceneGround() {
    if (!g_sceneDecor || !g_lit.ID) return;
    glm::mat4 m = Tm(0.0f, -0.05f, 0.0f) * Rxm(-PI * 0.5f) * Sm(13.0f, 8.0f, 1.0f);
    drawLit(g_plane, m, glm::vec3(0.98f, 0.94f, 0.85f), g_texCloth, 0.10f);
    // Low wooden border around the stage.
    drawShape(g_cube, glm::mat4(1.0f), {0, -0.12f, -8.0f}, 0, {26.0f, 0.14f, 0.22f}, {0.34f, 0.16f, 0.12f});
    drawShape(g_cube, glm::mat4(1.0f), {0, -0.12f, 8.0f}, 0, {26.0f, 0.14f, 0.22f}, {0.34f, 0.16f, 0.12f});
}

// Raised 3D frame, golden thread spools, and lights on the embroidery board.
void drawBoard3D() {
    if (!g_lit.ID) return;
    glm::mat4 oldView = g_view, oldProj = g_proj;
    glm::vec3 oldCam = g_camPos;
    g_view = board_camera.createViewMatrix();
    g_proj = boardProj();
    g_camPos = board_camera.Position;

    // The board uses its own perspective camera; the previous camera
    // state is restored at the end of this function.
    glm::vec3 wood(0.42f, 0.22f, 0.17f);
    glm::vec3 gold(0.91f, 0.70f, 0.29f);
    // Raised frame rails around the cloth, protruding towards the viewer (+Z).
    drawShape(g_cube, glm::mat4(1.0f), {0, 3.48f, 0.10f}, 0, {12.9f, 0.26f, 0.30f}, wood);
    drawShape(g_cube, glm::mat4(1.0f), {0, -3.48f, 0.10f}, 0, {12.9f, 0.26f, 0.30f}, wood);
    drawShape(g_cube, glm::mat4(1.0f), {-6.28f, 0, 0.10f}, 0, {0.26f, 7.2f, 0.30f}, wood);
    drawShape(g_cube, glm::mat4(1.0f), {6.28f, 0, 0.10f}, 0, {0.26f, 7.2f, 0.30f}, wood);

    // Three golden spools standing on the board; collecting one removes its mesh.
    for (int i = 0; i < 3; ++i) {
        if (g_spoolsGot[i]) continue;
        glm::vec2 sp = spoolPos(i);
        float pulse = 1.0f + 0.08f * sinf(g_tNow * 4.0f + i * 2.0f);
        glm::mat4 base = Tm(sp.x, sp.y, 0.10f) * Rxm(PI * 0.5f) * Sm(pulse);
        drawLit(g_cylinder, base * Tm(0, 0, 0), gold, 0, 0.75f);
        drawLit(g_cylinder, base * Sm(1.25f, 0.18f, 1.25f) * Tm(0, 0.55f, 0),
                glm::vec3(0.32f, 0.14f, 0.12f), 0, 0.4f);
    }

    // Shadow beneath the needle and small glowing lamp spheres at the frame corners.
    glm::mat4 shadow = Tm(g_needlePos.x + 0.06f, g_needlePos.y - 0.06f, 0.012f)
                     * Sm(0.16f, 0.16f, 0.004f);
    drawLit(g_cylinder, shadow, glm::vec3(0.18f, 0.13f, 0.10f), 0, 0.0f);
    glm::vec3 lamp(1.0f, 0.92f, 0.72f);
    drawShape(g_sphere, glm::mat4(1.0f), {-5.9f, 3.25f, 0.42f}, 0, glm::vec3(0.16f), lamp);
    drawShape(g_sphere, glm::mat4(1.0f), {5.9f, 3.25f, 0.42f}, 0, glm::vec3(0.16f), lamp);

    g_view = oldView;
    g_proj = oldProj;
    g_camPos = oldCam;
}
