#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "StaticModel.h"
#include "Shader.h"
#include "Texture.h"
#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_inverse.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <vector>
#include <iostream>
#include <limits>
#include <algorithm>

std::unordered_map<std::string, std::shared_ptr<StaticModel>> StaticModel::cache;

std::shared_ptr<StaticModel> StaticModel::Load(const std::string& path) {
    auto it = cache.find(path);
    if (it != cache.end()) {
        return it->second;
    }

    std::shared_ptr<StaticModel> model(new StaticModel());
    if (!model->LoadFromFile(path)) {
        std::cerr << "[StaticModel] Failed to load: " << path << std::endl;
        return nullptr;
    }

    cache[path] = model;
    return model;
}

// Interleaved layout: position(3) normal(3) texcoord(2) = 8 floats/vertex
bool StaticModel::LoadFromFile(const std::string& path) {
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        path,
        aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_GenSmoothNormals
    );

    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
        std::cerr << "[StaticModel] Assimp error: " << importer.GetErrorString() << std::endl;
        return false;
    }

    std::vector<float> vertexData;
    std::vector<unsigned int> indices;
    unsigned int vertexBase = 0;

    glm::vec3 minB(std::numeric_limits<float>::max());
    glm::vec3 maxB(std::numeric_limits<float>::lowest());

    for (unsigned int m = 0; m < scene->mNumMeshes; ++m) {
        const aiMesh* mesh = scene->mMeshes[m];

        for (unsigned int v = 0; v < mesh->mNumVertices; ++v) {
            float x = mesh->mVertices[v].x;
            float y = mesh->mVertices[v].y;
            float z = mesh->mVertices[v].z;
            vertexData.push_back(x);
            vertexData.push_back(y);
            vertexData.push_back(z);

            if (mesh->HasNormals()) {
                vertexData.push_back(mesh->mNormals[v].x);
                vertexData.push_back(mesh->mNormals[v].y);
                vertexData.push_back(mesh->mNormals[v].z);
            } else {
                vertexData.push_back(0.0f);
                vertexData.push_back(1.0f);
                vertexData.push_back(0.0f);
            }

            if (mesh->HasTextureCoords(0)) {
                vertexData.push_back(mesh->mTextureCoords[0][v].x);
                vertexData.push_back(mesh->mTextureCoords[0][v].y);
            } else {
                vertexData.push_back(0.0f);
                vertexData.push_back(0.0f);
            }

            minB.x = std::min(minB.x, x); maxB.x = std::max(maxB.x, x);
            minB.y = std::min(minB.y, y); maxB.y = std::max(maxB.y, y);
            minB.z = std::min(minB.z, z); maxB.z = std::max(maxB.z, z);
        }

        for (unsigned int f = 0; f < mesh->mNumFaces; ++f) {
            const aiFace& face = mesh->mFaces[f];
            for (unsigned int idx = 0; idx < face.mNumIndices; ++idx) {
                indices.push_back(vertexBase + face.mIndices[idx]);
            }
        }

        vertexBase += mesh->mNumVertices;
    }

    if (vertexData.empty() || indices.empty()) {
        std::cerr << "[StaticModel] No geometry found in: " << path << std::endl;
        return false;
    }

    center = (minB + maxB) * 0.5f;
    boundingRadius = glm::length(maxB - minB) * 0.5f;
    if (boundingRadius <= 0.0001f) boundingRadius = 1.0f;
    height = maxB.y - minB.y;
    if (height <= 0.0001f) height = 1.0f;

    indexCount = static_cast<unsigned int>(indices.size());

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertexData.size() * sizeof(float), vertexData.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    const GLsizei stride = 8 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    std::cout << "[StaticModel] Loaded " << path << " (" << vertexData.size() / 8
              << " verts, " << indexCount / 3 << " tris, radius=" << boundingRadius << ")" << std::endl;

    return true;
}

StaticModel::~StaticModel() {
    if (ebo) glDeleteBuffers(1, &ebo);
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);
}

void StaticModel::Draw(Shader& shader, const glm::mat4& modelMatrix, const glm::vec3& color,
                        std::shared_ptr<Texture> texture) const {
    shader.Use();
    shader.SetMat4("model", modelMatrix);
    shader.setMat3("normalMatrix", glm::inverseTranspose(glm::mat3(modelMatrix)));
    shader.SetVec3("objectColor", color);

    if (texture) {
        shader.setBool("useTexture", true);
        shader.setInt("diffuseTexture", 0);
        texture->Bind(0);
    } else {
        shader.setBool("useTexture", false);
    }

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
}
