#include "Scene.h"
#include "Camera.h"
#include "Window.h"
#include "Renderer.h"
#include "InfoPanel.h"
#include <string>

int main()
{
    Window window;
    enableDebugging();

    Camera camera(window, Scene::ROOM_WIDTH, Scene::ROOM_DEPTH, Scene::ROOM_HEIGHT);
    glfwSetCursorPosCallback(window.p_GLFWwindow(), Camera::mouse_callback);
    glfwSetWindowUserPointer(window.p_GLFWwindow(), &camera);

    Shader phongShader("../res/shaders/phong.vert", "../res/shaders/phong.frag");
    Scene scene;
    scene.registerColliders(camera);
    InfoPanel infoPanel(window.getWidth(), window.getHeight());

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    float lastTime = (float)glfwGetTime();
    bool spacePrev = false;

    while (!glfwWindowShouldClose(window.p_GLFWwindow()))
    {
        float now = (float)glfwGetTime();
        float dt  = now - lastTime;
        lastTime  = now;

        glClearColor(0.12f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        camera.processKeyboardInput(window.p_GLFWwindow());
        scene.update(camera.getPlayerPos(), dt);
        scene.render(phongShader, camera);

        bool spaceNow = glfwGetKey(window.p_GLFWwindow(), GLFW_KEY_SPACE) == GLFW_PRESS;
        if (spaceNow && !spacePrev)
            scene.triggerNearestAnimation();
        spacePrev = spaceNow;

        SceneObject *nearest = scene.getNearestObject();
        if (nearest)
        {
            std::string hint = nearest->isAnimating() ? "[SPACE] Stop animation" : "[SPACE] Play animation";
            infoPanel.render(nearest->getName(), nearest->getDescription() + "\n" + hint);
        }

        glfwSwapBuffers(window.p_GLFWwindow());
        glfwPollEvents();
    }

    return 0;
}
