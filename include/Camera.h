#pragma once

#include <vector>
#include "shader.h"
#include "Window.h"

struct Collider {
    glm::vec3 position;
    float radius;
};

class Camera
{
private:
    glm::vec3 cameraPos;
    glm::vec3 cameraFront;
    glm::vec3 cameraUp;

    float yaw;
    float pitch;
    float lastX;
    float lastY;
    bool firstMouse;

    float deltaTime;
    float lastFrame;
    float currentFrame;

    float roomWidth;
    float roomDepth;
    float roomHeight;

    std::vector<Collider> colliders;

public:
    Window &window;
    glm::mat4 view;
    glm::mat4 projection;

    Camera(Window &window, float roomWidth, float roomDepth, float roomHeight = 6.0f);
    ~Camera() = default;

    void addCollider(glm::vec3 position, float radius);
    void processKeyboardInput(GLFWwindow *window);
    static void mouse_callback(GLFWwindow *window, double xpos, double ypos);

    inline glm::vec3 getPlayerPos() const { return cameraPos; }
    inline glm::mat4 getViewMatrix() const { return view; }
    inline glm::mat4 getProjection() const { return projection; }
};
