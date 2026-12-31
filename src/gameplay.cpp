/*
 * STITCH IT ALIVE!
 * Needle movement, stitching progress, scoring, and screen input rules.
 */

#include "kantha_common.h"

void updatePlay(float dt) {
    if (g_champ.active && g_champ.paused) return;
    if (keyPressed(GLFW_KEY_V)) {
        g_board3D = !g_board3D;
        releaseMouse();    // The projection changed; ignore the previous cursor position.
    }
    if (keyPressed(GLFW_KEY_1)) g_ambientOn = !g_ambientOn;
    if (keyPressed(GLFW_KEY_2)) g_diffuseOn = !g_diffuseOn;
    if (keyPressed(GLFW_KEY_3)) g_specularOn = !g_specularOn;
    const LevelDef& L = g_levels[(size_t)g_levelIndex];
    const vector<glm::vec2>& path = L.path;
    int total = (int)path.size();

    g_levelTime += dt;
    // Combo and bonus pop-up timers
    if (g_comboTimer > 0.0f) { g_comboTimer -= dt; if (g_comboTimer <= 0.0f) g_combo = 0; }
    if (g_spoolMsgTimer > 0.0f) g_spoolMsgTimer -= dt;
    if (g_flashTimer > 0) g_flashTimer -= dt;
    if (g_graceTimer > 0) g_graceTimer -= dt;

    // Input direction
    glm::vec2 wish(0.0f);
    bool keyMove = false;
    // In a championship each player only has their own keys.
    bool useArrows = !g_champ.active || g_champ.player == 1;
    bool useWasd = !g_champ.active || g_champ.player == 0;
    if ((useArrows && keyDown(GLFW_KEY_LEFT)) || (useWasd && keyDown(GLFW_KEY_A))) { wish.x -= 1.0f; keyMove = true; }
    if ((useArrows && keyDown(GLFW_KEY_RIGHT)) || (useWasd && keyDown(GLFW_KEY_D))) { wish.x += 1.0f; keyMove = true; }
    if ((useArrows && keyDown(GLFW_KEY_UP)) || (useWasd && keyDown(GLFW_KEY_W))) { wish.y += 1.0f; keyMove = true; }
    if ((useArrows && keyDown(GLFW_KEY_DOWN)) || (useWasd && keyDown(GLFW_KEY_S))) { wish.y -= 1.0f; keyMove = true; }
    if (keyMove) {
        if (glm::length(wish) > 0.0f) wish = glm::normalize(wish);
        g_useMouse = false;
    }

    g_mouseWorld = mouseWorldPos();
    double mouseX = 0.0, mouseY = 0.0;
    glfwGetCursorPos(g_window, &mouseX, &mouseY);
    glm::vec2 mouseWindow((float)mouseX, (float)mouseY);
    if (g_mouseReset) {
        g_prevMouseWindow = mouseWindow;
        g_mouseReset = false;
    } else if (!keyMove && glm::length(mouseWindow - g_prevMouseWindow) > 1.0f) {
        g_useMouse = true; // Keyboard input has priority while a movement key is held.
    }
    g_prevMouseWindow = mouseWindow;

    // Mouse steering works in practice and in championship turns alike.

    if (g_useMouse) {
        glm::vec2 d = g_mouseWorld - g_needlePos;
        float len = glm::length(d);
        if (len > 0.04f) wish += glm::normalize(d) * min(len * 1.8f, 1.3f);
    }

    // Needle motion: acceleration followed by damping for smooth movement
    g_needleVel += wish * 20.0f * dt;
    g_needleVel *= expf(-4.0f * dt);
    g_needlePos += g_needleVel * dt;
    g_needlePos.x = clampf(g_needlePos.x, -6.05f, 6.05f);
    g_needlePos.y = clampf(g_needlePos.y, -3.15f, 3.15f);

    float speed = glm::length(g_needleVel);
    if (speed > 0.15f) g_needleDir = atan2f(g_needleVel.y, g_needleVel.x);

    // Thread trail containing recent needle positions
    if (g_threadTrail.empty() || glm::length(g_needlePos - g_threadTrail.back()) > 0.035f) {
        g_threadTrail.push_back(g_needlePos);
        if (g_threadTrail.size() > 70) g_threadTrail.erase(g_threadTrail.begin());
    }

    // Advance stitch progress when the needle is close to the path
    float bestD = 1e9f;
    int bestI = g_progress - 1;
    int hi = min(total - 1, g_progress + (g_champ.active ? 4 : 6));   // Small look-ahead window for stitch detection.
    for (int i = g_progress; i <= hi; ++i) {
        float d = glm::length(g_needlePos - path[(size_t)i]);
        if (d < bestD) { bestD = d; bestI = i; }
    }
    // Advance stitches only while the needle moves forward along the path
    glm::vec2 forward = path[(size_t)min(g_progress, total - 1)] - path[(size_t)g_progress - 1];
    if (g_progress < total && glm::dot(g_needleVel, forward) > 0.0f && bestD < 0.38f && bestI + 1 > g_progress) {
        int gained = (bestI + 1) - g_progress;
        int previousCombo = g_combo;
        bool comboActive = g_comboTimer > 0.0f;
        int finalCombo = comboActive ? min(previousCombo + gained, 99) : gained;
        int perStitch = 10 + min(finalCombo, 20);
        // Record one snapshot per stitch so multi-point frames also undo correctly.
        for (int step = 0; step < gained; ++step) {
            recordUndoSnapshot();
            ++g_progress;
            g_combo = comboActive ? min(previousCombo + step + 1, 99) : step + 1;
            g_comboTimer = 1.2f;
            g_stitchScores.push_back(perStitch);
            g_score += perStitch;
        }
    }

    // Break the thread if the needle remains too far from the path
    if (g_graceTimer <= 0.0f) {
        float md = 1e9f;
        for (int i = 0; i < total; ++i)
            md = min(md, glm::length(g_needlePos - path[(size_t)i]));
        if (md > 0.62f) g_offPathTime += dt;
        else g_offPathTime = max(0.0f, g_offPathTime - dt * 2.5f);
        if (g_offPathTime > 0.85f) breakThread();
        if (g_screen != PLAY) return;   // Stop updating after game over.
    }

    // Collect a golden spool for a 250-point bonus
    for (int i = 0; i < 3; ++i) {
        if (!g_spoolsGot[i] && glm::length(g_needlePos - spoolPos(i)) < 0.40f) {
            g_spoolsGot[i] = true;               // Mark the spool as collected.
            g_score += 250;
            g_comboTimer = 1.2f;                 // Refresh the combo timer as well.
            g_spoolMsgPos = spoolPos(i);
            g_spoolMsgValue = 250;
            g_spoolMsgTimer = 1.0f;
        }
    }

    if (g_champ.active) champTrack(dt);   // Accuracy, clock, and end of turn.
    else if (g_screen == PLAY && g_progress >= total) {
        g_screen = CELEBRATE;
        g_celebrateTime = 0.0f;
    }
}

void handleDiscreteKeys() {
    switch (g_screen) {
    case MENU:
        if (keyPressed(GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(g_window, true);
        else if (keyPressed(GLFW_KEY_H)) g_screen = HELP;
        else if (keyPressed(GLFW_KEY_ENTER) || keyPressed(GLFW_KEY_C)) startChampionship();
        else {
            for (int i = 0; i < (int)g_levels.size() && i < 9; ++i)
                if (keyPressed(GLFW_KEY_1 + i)) startLevel(i);
        }
        break;
    case HELP:
        if (keyPressed(GLFW_KEY_ESCAPE) || keyPressed(GLFW_KEY_H)) g_screen = MENU;
        break;
    case TURN_INTRO:
    case LEVEL_RESULT:
    case FINAL_RESULT:
        champKeys();
        break;
    case PLAY:
        if (g_champ.active) { champKeys(); break; }
        if (keyPressed(GLFW_KEY_ESCAPE)) g_screen = MENU;
        else if (keyPressed(GLFW_KEY_R)) loadLevel(g_levelIndex);
        else if (keyPressed(GLFW_KEY_U) || keyPressed(GLFW_KEY_BACKSPACE)) {
            undoStitch();
        }
        break;
    case CELEBRATE:
        if (g_champ.active) { champKeys(); break; }
        if ((keyPressed(GLFW_KEY_ENTER) || keyPressed(GLFW_KEY_SPACE) || mouseClicked()) && g_celebrateTime > 0.9f) {
            if (g_levelIndex + 1 < (int)g_levels.size()) startLevel(g_levelIndex + 1);
            else { loadLevel(0); g_screen = MENU; }
        } else if (keyPressed(GLFW_KEY_ESCAPE)) g_screen = MENU;
        break;
    case GAMEOVER:
        if (keyPressed(GLFW_KEY_ENTER) || keyPressed(GLFW_KEY_R) || mouseClicked()) startLevel(g_levelIndex);
        else if (keyPressed(GLFW_KEY_ESCAPE)) g_screen = MENU;
        break;
    }
}
