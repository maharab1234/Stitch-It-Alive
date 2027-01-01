#ifndef KANTHA_BASIC_CAMERA_H
#define KANTHA_BASIC_CAMERA_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Reusable look-at camera: eye position, focus point, up axis, and field of view.
class BasicCamera {
public:
    glm::vec3 Position, Target, Up;
    float Zoom;

    // Defaults sit five units back from the origin, looking at it, with
    // a 45-degree vertical field of view stored in Zoom.
    BasicCamera(float x = 0.0f, float y = 0.0f, float z = 5.0f,
                float tx = 0.0f, float ty = 0.0f, float tz = 0.0f)
        : Position(x, y, z), Target(tx, ty, tz), Up(0.0f, 0.0f, 1.0f), Zoom(45.0f) {}

    // View matrix places the world as seen from Position toward Target.
    glm::mat4 createViewMatrix() const { return glm::lookAt(Position, Target, Up); }
};

#endif // KANTHA_BASIC_CAMERA_H
