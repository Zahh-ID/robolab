#pragma once
#include <vector>
#include <memory>
#include "SceneObject.h"
#include "Light.h"
#include "Camera.h"
#include "textures.h"

class Scene {
private:
    std::vector<std::unique_ptr<SceneObject>> objects;
    std::unique_ptr<SceneObject> room;
    PointLight lights[2];
    std::unique_ptr<Texture> floorTex;
    std::vector<std::unique_ptr<Texture>> posterTextures;

    SceneObject *nearestObject;

    void buildRoom();
    void buildPosters();
    void buildRobotisOP3();
    void buildTurtleBot3();
    void buildHROS1(glm::vec3 pos, const std::string &unitName);
    void buildThormang3();
    void buildHusky();

public:
    static constexpr float ROOM_WIDTH = 20.0f;
    static constexpr float ROOM_DEPTH = 15.0f;
    static constexpr float ROOM_HEIGHT = 5.0f;

    Scene();

    void update(const glm::vec3 &playerPos, float dt);
    void render(Shader &phongShader, const Camera &camera);
    void triggerNearestAnimation();

    SceneObject *getNearestObject() const { return nearestObject; }
    void registerColliders(Camera &camera) const;
};
