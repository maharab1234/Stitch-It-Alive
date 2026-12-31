/*
 * STITCH IT ALIVE!
 * Viewport, keyboard, mouse, and board-camera input handling.
 */

#include "kantha_common.h"

void setViewport() { glViewport(g_vpX, g_vpY, g_fbW, g_fbH); }

void updateViewport() {
    glfwGetFramebufferSize(g_window, &g_rawW, &g_rawH);
    if (g_rawW <= 0 || g_rawH <= 0) { g_rawW = SCR_W; g_rawH = SCR_H; }
    g_fbW = g_rawW;
    g_fbH = g_rawW * 9 / 16;
    if (g_fbH > g_rawH) { g_fbH = g_rawH; g_fbW = g_rawH * 16 / 9; }
    g_fbW = max(1, g_fbW);
    g_fbH = max(1, g_fbH);
    g_vpX = (g_rawW - g_fbW) / 2;
    g_vpY = (g_rawH - g_fbH) / 2;
}

bool keyPressed(int key) {
    if (key < 0 || key > GLFW_KEY_LAST) return false;
    if (find(g_keyEvents.begin(), g_keyEvents.end(), key) != g_keyEvents.end()) return true;
    size_t k = (size_t)key;
    return g_curKeys[k] && !g_prevKeys[k];
}

bool keyDown(int key) {
    if (key < 0 || key > GLFW_KEY_LAST) return false;
    return g_curKeys[(size_t)key] != 0;
}

void keyCallback(GLFWwindow*, int key, int, int action, int) {
    if (action == GLFW_PRESS && key >= 0 && key <= GLFW_KEY_LAST)
        g_keyEvents.push_back(key);
}

bool mouseClicked() { return g_mouseClick; }

void mouseButtonCallback(GLFWwindow*, int button, int action, int) {
    if (action == GLFW_PRESS && button == GLFW_MOUSE_BUTTON_LEFT) g_mouseClick = true;
}

void clearKeyEvents() { g_keyEvents.clear(); g_mouseClick = false; }

bool in3D() { return g_board3D && g_screen == PLAY; }

glm::mat4 boardProj() { return glm::perspective(glm::radians(board_camera.Zoom), WORLD_W / WORLD_H, 0.1f, 100.0f); }

glm::mat4 boardMVP() { return in3D() ? boardProj() * board_camera.createViewMatrix() : ortho2D(); }

glm::vec2 mouseWorldPos() {
    double mx = 0, my = 0;
    glfwGetCursorPos(g_window, &mx, &my);
    int ww = 1, wh = 1;
    glfwGetWindowSize(g_window, &ww, &wh);
    float px = (float)mx * g_rawW / (float)max(1, ww);
    float py = (float)my * g_rawH / (float)max(1, wh);
    float fx = (px - g_vpX) / (float)g_fbW;
    float fy = (py - (g_rawH - g_vpY - g_fbH)) / (float)g_fbH;
    // Keep the cursor inside the 16:9 drawing area, including letterbox bars.
    fx = clampf(fx, 0.0f, 1.0f);
    fy = clampf(fy, 0.0f, 1.0f);
    if (in3D()) { // Cast a ray from the camera through the cursor to the cloth plane.
        glm::mat4 inv = glm::inverse(boardMVP());
        glm::vec4 a = inv * glm::vec4(2 * fx - 1, 1 - 2 * fy, -1, 1), b = inv * glm::vec4(2 * fx - 1, 1 - 2 * fy, 1, 1);
        glm::vec3 n = glm::vec3(a) / a.w, f = glm::vec3(b) / b.w;
        float denom = n.z - f.z;
        if (fabsf(denom) > 1e-5f)
            return glm::vec2(n + (f - n) * (n.z / denom));
        return g_needlePos; // Fallback for a ray parallel to the cloth.
    }
    return glm::vec2(fx * WORLD_W - WORLD_W * 0.5f, (1.0f - fy) * WORLD_H - WORLD_H * 0.5f);
}

void releaseMouse() {
    g_useMouse = false;
    g_mouseReset = true;   // Ignore the resting cursor until it moves again.
}
