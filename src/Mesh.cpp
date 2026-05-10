#include "Mesh.h"
#include <cmath>
#include <cstdio>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Mesh::~Mesh()
{
    if (VAO)
    {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
    }
}

Mesh::Mesh(Mesh &&other) noexcept
    : VAO(other.VAO), VBO(other.VBO), EBO(other.EBO), indexCount(other.indexCount)
{
    other.VAO = 0;
    other.VBO = 0;
    other.EBO = 0;
    other.indexCount = 0;
}

Mesh &Mesh::operator=(Mesh &&other) noexcept
{
    if (this != &other)
    {
        if (VAO)
        {
            glDeleteVertexArrays(1, &VAO);
            glDeleteBuffers(1, &VBO);
            glDeleteBuffers(1, &EBO);
        }
        VAO = other.VAO;
        VBO = other.VBO;
        EBO = other.EBO;
        indexCount = other.indexCount;
        other.VAO = 0;
        other.VBO = 0;
        other.EBO = 0;
        other.indexCount = 0;
    }
    return *this;
}

void Mesh::upload(const std::vector<PhongVertex> &vertices,
                  const std::vector<unsigned int> &indices)
{
    indexCount = indices.size();

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(PhongVertex), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(PhongVertex), (void *)offsetof(PhongVertex, position));
    glEnableVertexAttribArray(0);
    // normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(PhongVertex), (void *)offsetof(PhongVertex, normal));
    glEnableVertexAttribArray(1);
    // texCoord
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(PhongVertex), (void *)offsetof(PhongVertex, texCoord));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Mesh::draw() const
{
    if (VAO == 0)
        return;
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

Mesh Mesh::createBox(float width, float height, float depth)
{
    float hw = width / 2.0f;
    float hh = height / 2.0f;
    float hd = depth / 2.0f;

    std::vector<PhongVertex> verts;
    std::vector<unsigned int> inds;

    auto addFace = [&](glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 normal) {
        unsigned int base = verts.size();
        verts.push_back({p0, normal, {0.0f, 0.0f}});
        verts.push_back({p1, normal, {1.0f, 0.0f}});
        verts.push_back({p2, normal, {1.0f, 1.0f}});
        verts.push_back({p3, normal, {0.0f, 1.0f}});
        inds.push_back(base + 0);
        inds.push_back(base + 1);
        inds.push_back(base + 2);
        inds.push_back(base + 2);
        inds.push_back(base + 3);
        inds.push_back(base + 0);
    };

    // Front (+Z)
    addFace({-hw, -hh, hd}, {hw, -hh, hd}, {hw, hh, hd}, {-hw, hh, hd}, {0, 0, 1});
    // Back (-Z)
    addFace({hw, -hh, -hd}, {-hw, -hh, -hd}, {-hw, hh, -hd}, {hw, hh, -hd}, {0, 0, -1});
    // Right (+X)
    addFace({hw, -hh, hd}, {hw, -hh, -hd}, {hw, hh, -hd}, {hw, hh, hd}, {1, 0, 0});
    // Left (-X)
    addFace({-hw, -hh, -hd}, {-hw, -hh, hd}, {-hw, hh, hd}, {-hw, hh, -hd}, {-1, 0, 0});
    // Top (+Y)
    addFace({-hw, hh, hd}, {hw, hh, hd}, {hw, hh, -hd}, {-hw, hh, -hd}, {0, 1, 0});
    // Bottom (-Y)
    addFace({-hw, -hh, -hd}, {hw, -hh, -hd}, {hw, -hh, hd}, {-hw, -hh, hd}, {0, -1, 0});

    Mesh mesh;
    mesh.upload(verts, inds);
    return mesh;
}

Mesh Mesh::createPlane(float width, float depth, float texRepeat)
{
    float hw = width / 2.0f;
    float hd = depth / 2.0f;

    std::vector<PhongVertex> verts = {
        {{-hw, 0, hd}, {0, 1, 0}, {0, 0}},
        {{hw, 0, hd}, {0, 1, 0}, {texRepeat, 0}},
        {{hw, 0, -hd}, {0, 1, 0}, {texRepeat, texRepeat}},
        {{-hw, 0, -hd}, {0, 1, 0}, {0, texRepeat}},
    };
    std::vector<unsigned int> inds = {0, 1, 2, 2, 3, 0};

    Mesh mesh;
    mesh.upload(verts, inds);
    return mesh;
}

Mesh Mesh::createCylinder(float radius, float height, int segments)
{
    std::vector<PhongVertex> verts;
    std::vector<unsigned int> inds;
    float halfH = height / 2.0f;

    // Side vertices
    for (int i = 0; i <= segments; i++)
    {
        float angle = 2.0f * M_PI * i / segments;
        float x = cos(angle);
        float z = sin(angle);
        float u = (float)i / segments;

        glm::vec3 normal = glm::vec3(x, 0.0f, z);
        verts.push_back({{radius * x, -halfH, radius * z}, normal, {u, 0.0f}});
        verts.push_back({{radius * x, halfH, radius * z}, normal, {u, 1.0f}});
    }

    // Side indices
    for (int i = 0; i < segments; i++)
    {
        unsigned int b = i * 2;
        inds.push_back(b);
        inds.push_back(b + 1);
        inds.push_back(b + 3);
        inds.push_back(b);
        inds.push_back(b + 3);
        inds.push_back(b + 2);
    }

    // Top cap
    unsigned int topCenter = verts.size();
    verts.push_back({{0, halfH, 0}, {0, 1, 0}, {0.5f, 0.5f}});
    for (int i = 0; i <= segments; i++)
    {
        float angle = 2.0f * M_PI * i / segments;
        float x = cos(angle);
        float z = sin(angle);
        verts.push_back({{radius * x, halfH, radius * z}, {0, 1, 0}, {0.5f + 0.5f * x, 0.5f + 0.5f * z}});
    }
    for (int i = 0; i < segments; i++)
    {
        inds.push_back(topCenter);
        inds.push_back(topCenter + 1 + i);
        inds.push_back(topCenter + 2 + i);
    }

    // Bottom cap
    unsigned int botCenter = verts.size();
    verts.push_back({{0, -halfH, 0}, {0, -1, 0}, {0.5f, 0.5f}});
    for (int i = 0; i <= segments; i++)
    {
        float angle = 2.0f * M_PI * i / segments;
        float x = cos(angle);
        float z = sin(angle);
        verts.push_back({{radius * x, -halfH, radius * z}, {0, -1, 0}, {0.5f + 0.5f * x, 0.5f + 0.5f * z}});
    }
    for (int i = 0; i < segments; i++)
    {
        inds.push_back(botCenter);
        inds.push_back(botCenter + 2 + i);
        inds.push_back(botCenter + 1 + i);
    }

    Mesh mesh;
    mesh.upload(verts, inds);
    return mesh;
}

Mesh Mesh::createCone(float radius, float height, int segments)
{
    std::vector<PhongVertex> verts;
    std::vector<unsigned int> inds;

    float slope = radius / height;

    // Side
    unsigned int tipIdx = 0;
    verts.push_back({{0, height, 0}, {0, 1, 0}, {0.5f, 1.0f}});

    for (int i = 0; i <= segments; i++)
    {
        float angle = 2.0f * M_PI * i / segments;
        float x = cos(angle);
        float z = sin(angle);
        glm::vec3 normal = glm::normalize(glm::vec3(x, slope, z));
        verts.push_back({{radius * x, 0, radius * z}, normal, {(float)i / segments, 0.0f}});
    }
    for (int i = 0; i < segments; i++)
    {
        inds.push_back(tipIdx);
        inds.push_back(1 + i + 1);
        inds.push_back(1 + i);
    }

    // Bottom cap
    unsigned int botCenter = verts.size();
    verts.push_back({{0, 0, 0}, {0, -1, 0}, {0.5f, 0.5f}});
    for (int i = 0; i <= segments; i++)
    {
        float angle = 2.0f * M_PI * i / segments;
        float x = cos(angle);
        float z = sin(angle);
        verts.push_back({{radius * x, 0, radius * z}, {0, -1, 0}, {0.5f + 0.5f * x, 0.5f + 0.5f * z}});
    }
    for (int i = 0; i < segments; i++)
    {
        inds.push_back(botCenter);
        inds.push_back(botCenter + 2 + i);
        inds.push_back(botCenter + 1 + i);
    }

    Mesh mesh;
    mesh.upload(verts, inds);
    return mesh;
}

Mesh Mesh::createDisc(float radius, int segments)
{
    std::vector<PhongVertex> verts;
    std::vector<unsigned int> inds;

    verts.push_back({{0, 0, 0}, {0, 1, 0}, {0.5f, 0.5f}});
    for (int i = 0; i <= segments; i++)
    {
        float angle = 2.0f * M_PI * i / segments;
        float x = cos(angle);
        float z = sin(angle);
        verts.push_back({{radius * x, 0, radius * z}, {0, 1, 0}, {0.5f + 0.5f * x, 0.5f + 0.5f * z}});
    }
    for (int i = 0; i < segments; i++)
    {
        inds.push_back(0);
        inds.push_back(1 + i);
        inds.push_back(2 + i);
    }

    Mesh mesh;
    mesh.upload(verts, inds);
    return mesh;
}

Mesh Mesh::loadSTL(const std::string &filepath, float scale, bool mirrorX)
{
    float mx = mirrorX ? -1.0f : 1.0f;
    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(filepath,
        aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_GenNormals);
    if (!scene || !scene->HasMeshes())
    {
        fprintf(stderr, "Assimp: failed to load STL: %s\n", filepath.c_str());
        return Mesh();
    }
    std::vector<PhongVertex> verts;
    std::vector<unsigned int> inds;
    unsigned int base = 0;
    for (unsigned int mi = 0; mi < scene->mNumMeshes; mi++)
    {
        aiMesh *mesh = scene->mMeshes[mi];
        for (unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            const aiVector3D &p = mesh->mVertices[i];
            const aiVector3D &n = mesh->mNormals[i];
            PhongVertex v;
            v.position = glm::vec3(p.x * scale * mx, p.z * scale, -p.y * scale);
            v.normal   = glm::normalize(glm::vec3(n.x * mx, n.z, -n.y));
            v.texCoord = glm::vec2(0.0f);
            verts.push_back(v);
        }
        for (unsigned int fi = 0; fi < mesh->mNumFaces; fi++)
        {
            const aiFace &face = mesh->mFaces[fi];
            if (mirrorX)
            {
                inds.push_back(base + face.mIndices[0]);
                inds.push_back(base + face.mIndices[2]);
                inds.push_back(base + face.mIndices[1]);
            }
            else
            {
                for (unsigned int j = 0; j < face.mNumIndices; j++)
                    inds.push_back(base + face.mIndices[j]);
            }
        }
        base += mesh->mNumVertices;
    }
    Mesh result;
    result.upload(verts, inds);
    return result;
}

// ── Assimp-based GLTF/GLB loaders ─────────────────────────────────────

std::vector<Mesh> Mesh::loadGLTF(const std::string &gltfPath, float scale)
{
    std::vector<Mesh> result;
    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(gltfPath,
        aiProcess_Triangulate | aiProcess_JoinIdenticalVertices |
        aiProcess_GenSmoothNormals | aiProcess_PreTransformVertices);
    if (!scene || !scene->HasMeshes())
    {
        fprintf(stderr, "Assimp: failed to load GLTF: %s\n", gltfPath.c_str());
        return result;
    }
    for (unsigned int mi = 0; mi < scene->mNumMeshes; mi++)
    {
        aiMesh *mesh = scene->mMeshes[mi];
        std::vector<PhongVertex> verts(mesh->mNumVertices);
        for (unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            const aiVector3D &p = mesh->mVertices[i];
            const aiVector3D &n = mesh->mNormals[i];
            verts[i].position = glm::vec3(p.x * scale, p.y * scale, p.z * scale);
            verts[i].normal   = glm::normalize(glm::vec3(n.x, n.y, n.z));
            verts[i].texCoord = glm::vec2(0.0f);
        }
        std::vector<unsigned int> inds;
        inds.reserve(mesh->mNumFaces * 3);
        for (unsigned int fi = 0; fi < mesh->mNumFaces; fi++)
        {
            const aiFace &face = mesh->mFaces[fi];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
                inds.push_back(face.mIndices[j]);
        }
        Mesh m;
        m.upload(verts, inds);
        result.push_back(std::move(m));
    }
    fprintf(stderr, "Assimp: loaded GLTF '%s' (%u meshes)\n", gltfPath.c_str(), scene->mNumMeshes);
    return result;
}

std::vector<GltfMesh> loadGLTFColored(const std::string &gltfPath, float scale)
{
    std::vector<GltfMesh> result;
    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(gltfPath,
        aiProcess_Triangulate | aiProcess_JoinIdenticalVertices |
        aiProcess_GenSmoothNormals | aiProcess_PreTransformVertices);
    if (!scene || !scene->HasMeshes())
    {
        fprintf(stderr, "Assimp: failed to load GLTF: %s\n", gltfPath.c_str());
        return result;
    }
    for (unsigned int mi = 0; mi < scene->mNumMeshes; mi++)
    {
        aiMesh *mesh = scene->mMeshes[mi];
        glm::vec3 color(0.6f, 0.6f, 0.6f);
        if (mesh->mMaterialIndex < scene->mNumMaterials)
        {
            aiMaterial *mat = scene->mMaterials[mesh->mMaterialIndex];
            aiColor4D c;
            if (mat->Get(AI_MATKEY_BASE_COLOR, c) == AI_SUCCESS)
                color = glm::vec3(c.r, c.g, c.b);
            else if (mat->Get(AI_MATKEY_COLOR_DIFFUSE, c) == AI_SUCCESS)
                color = glm::vec3(c.r, c.g, c.b);
        }
        std::vector<PhongVertex> verts(mesh->mNumVertices);
        for (unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            const aiVector3D &p = mesh->mVertices[i];
            const aiVector3D &n = mesh->mNormals[i];
            verts[i].position = glm::vec3(p.x * scale, p.y * scale, p.z * scale);
            verts[i].normal   = glm::normalize(glm::vec3(n.x, n.y, n.z));
            verts[i].texCoord = glm::vec2(0.0f);
        }
        std::vector<unsigned int> inds;
        inds.reserve(mesh->mNumFaces * 3);
        for (unsigned int fi = 0; fi < mesh->mNumFaces; fi++)
        {
            const aiFace &face = mesh->mFaces[fi];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
                inds.push_back(face.mIndices[j]);
        }
        Mesh m;
        m.upload(verts, inds);
        GltfMesh gm;
        gm.mesh  = std::move(m);
        gm.color = color;
        result.push_back(std::move(gm));
    }
    fprintf(stderr, "Assimp: loaded GLTF (colored) '%s' (%u meshes)\n", gltfPath.c_str(), scene->mNumMeshes);
    return result;
}
