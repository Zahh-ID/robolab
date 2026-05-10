#pragma once
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "glad/glad.h"
#include "Mesh.h"
#include "Material.h"
#include "shader.h"

struct MeshPart {
    Mesh mesh;
    Material material;
    glm::mat4 localTransform;
    GLuint textureID = 0;
};

class SceneObject {
private:
    std::vector<MeshPart> parts;
    glm::mat4 worldTransform;
    glm::vec3 position;

    std::string name;
    std::string description;
    float interactionRadius;

public:
    SceneObject(const std::string &name, const std::string &desc,
                glm::vec3 position, float interactionRadius = 3.5f);

    void addPart(Mesh &&mesh, const Material &mat,
                 const glm::mat4 &localTransform = glm::mat4(1.0f),
                 GLuint textureID = 0);

    void draw(Shader &shader) const;
    void update(float dt);

    void setAnimation(std::function<void(std::vector<MeshPart>&, float)> fn);
    void toggleAnimation();
    bool isAnimating() const { return animating; }

    glm::vec3 getPosition() const { return position; }
    const std::string &getName() const { return name; }
    const std::string &getDescription() const { return description; }
    float getInteractionRadius() const { return interactionRadius; }

private:
    std::function<void(std::vector<MeshPart>&, float)> animFunc;
    float animTime = 0.0f;
    bool animating = false;
};
