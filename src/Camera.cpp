#include "Camera.h"

Camera::Camera(Window &window, float roomWidth, float roomDepth, float roomHeight)
    : cameraPos(glm::vec3(roomWidth / 2.0f, 1.7f, roomDepth / 2.0f)),
      cameraFront(glm::vec3(0.0f, 0.0f, -1.0f)),
      cameraUp(glm::vec3(0.0f, 1.0f, 0.0f)),
      window(window),
      roomWidth(roomWidth), roomDepth(roomDepth), roomHeight(roomHeight),
      yaw(-90.0f), pitch(0.0f),
      lastX(window.getWidth() / 2.0f),
      lastY(window.getHeight() / 2.0f),
      firstMouse(true),
      deltaTime(0.0f), lastFrame(0.0f), currentFrame(0.0f),
      view(glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp))
{
    projection = glm::perspective(
        glm::radians(60.0f),
        (float)window.getWidth() / (float)window.getHeight(),
        0.1f, 100.0f);
}

void Camera::processKeyboardInput(GLFWwindow *window)
{
    currentFrame = glfwGetTime();
    deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float cameraSpeed = 4.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        cameraSpeed *= 2.5f;

    // Movement on XZ plane only (no flying)
    glm::vec3 frontXZ = glm::normalize(glm::vec3(cameraFront.x, 0.0f, cameraFront.z));
    glm::vec3 right = glm::normalize(glm::cross(frontXZ, cameraUp));

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += cameraSpeed * frontXZ;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= cameraSpeed * frontXZ;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= right * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += right * cameraSpeed;

    // Clamp to room boundaries
    cameraPos.x = glm::clamp(cameraPos.x, 0.5f, roomWidth - 0.5f);
    cameraPos.z = glm::clamp(cameraPos.z, 0.5f, roomDepth - 0.5f);
    cameraPos.y = 1.7f;

    // Push out of colliders
    for (const auto &col : colliders)
    {
        float dx = cameraPos.x - col.position.x;
        float dz = cameraPos.z - col.position.z;
        float dist = sqrtf(dx * dx + dz * dz);
        if (dist < col.radius && dist > 0.001f)
        {
            float push = (col.radius - dist) / dist;
            cameraPos.x += dx * push;
            cameraPos.z += dz * push;
        }
    }

    view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
}

void Camera::addCollider(glm::vec3 position, float radius)
{
    colliders.push_back({position, radius});
}

void Camera::mouse_callback(GLFWwindow *window, double xpos, double ypos)
{
    Camera *camera = static_cast<Camera *>(glfwGetWindowUserPointer(window));
    if (camera->firstMouse)
    {
        camera->lastX = xpos;
        camera->lastY = ypos;
        camera->firstMouse = false;
    }

    float xoffset = xpos - camera->lastX;
    float yoffset = camera->lastY - ypos;
    camera->lastX = xpos;
    camera->lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    camera->yaw += xoffset;
    camera->pitch += yoffset;

    if (camera->pitch > 89.0f)
        camera->pitch = 89.0f;
    if (camera->pitch < -89.0f)
        camera->pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch));
    front.y = sin(glm::radians(camera->pitch));
    front.z = sin(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch));
    camera->cameraFront = glm::normalize(front);
}
