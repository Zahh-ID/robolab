#pragma once
#include <string>
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>

struct PhongVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
};

class Mesh {
private:
    GLuint VAO, VBO, EBO;
    unsigned int indexCount;

public:
    void upload(const std::vector<PhongVertex> &vertices,
                const std::vector<unsigned int> &indices);
    Mesh() : VAO(0), VBO(0), EBO(0), indexCount(0) {}
    ~Mesh();

    static Mesh createBox(float width, float height, float depth);
    static Mesh createCylinder(float radius, float height, int segments = 16);
    static Mesh createCone(float radius, float height, int segments = 16);
    static Mesh createPlane(float width, float depth, float texRepeat = 1.0f);
    static Mesh createDisc(float radius, int segments = 16);
    static Mesh loadSTL(const std::string &filepath, float scale = 1.0f, bool mirrorX = false);
    static std::vector<Mesh> loadGLTF(const std::string &gltfPath, float scale = 1.0f);

    void draw() const;

    Mesh(const Mesh &) = delete;
    Mesh &operator=(const Mesh &) = delete;
    Mesh(Mesh &&other) noexcept;
    Mesh &operator=(Mesh &&other) noexcept;
};

struct GltfMesh {
    Mesh mesh;
    glm::vec3 color;
};

std::vector<GltfMesh> loadGLTFColored(const std::string &gltfPath, float scale = 1.0f);
