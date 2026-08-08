#include "Skybox.h"
#include "Shader.h"
#include "Texture.h"
#include "../camera/Camera.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

Skybox::Skybox() {
    shader = std::make_unique<Shader>("shaders/skybox.vert", "shaders/skybox.frag");
    BuildSphere();
}

Skybox::~Skybox() {
    if (ebo) glDeleteBuffers(1, &ebo);
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);
}

void Skybox::BuildSphere() {
    int segments = 32;
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    for (int i = 0; i <= segments; ++i) {
        float lat = glm::pi<float>() * (-0.5f + (float)i / segments);
        float sinLat = sin(lat), cosLat = cos(lat);
        for (int j = 0; j <= segments; ++j) {
            float lng = 2.0f * glm::pi<float>() * (float)j / segments;
            float sinLng = sin(lng), cosLng = cos(lng);
            float x = cosLat * cosLng, y = sinLat, z = cosLat * sinLng;

            vertices.push_back(x); vertices.push_back(y); vertices.push_back(z);
            vertices.push_back(-x); vertices.push_back(-y); vertices.push_back(-z); // inward normal (unused by skybox shader)
            vertices.push_back((float)j / segments);
            vertices.push_back((float)i / segments);
        }
    }
    for (int i = 0; i < segments; ++i) {
        for (int j = 0; j < segments; ++j) {
            int a = i * (segments + 1) + j;
            int b = a + segments + 1;
            // Reversed winding vs the normal sphere so the visible faces
            // point inward, since the camera sits inside this sphere.
            indices.push_back(a); indices.push_back(a + 1); indices.push_back(b);
            indices.push_back(b); indices.push_back(a + 1); indices.push_back(b + 1);
        }
    }

    indexCount = (unsigned int)indices.size();

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    GLsizei stride = 8 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Skybox::AddZone(const std::string& texturePath) {
    zoneTextures.push_back(Texture::Load(texturePath));
}

void Skybox::Draw(Camera& camera, const glm::mat4& projection, float distanceMeters, float zoneLength) {
    if (zoneTextures.empty()) return;

    int zoneIndex = (int)(distanceMeters / zoneLength) % (int)zoneTextures.size();
    if (zoneIndex < 0) zoneIndex = 0;
    auto tex = zoneTextures[zoneIndex];
    if (!tex) return;

    // Night zone (assumed last in the list) reads darker/bluer.
    glm::vec3 tint = (zoneIndex == (int)zoneTextures.size() - 1)
        ? glm::vec3(0.35f, 0.4f, 0.6f)
        : glm::vec3(1.0f, 1.0f, 1.0f);

    GLboolean depthMaskWas;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMaskWas);
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_LEQUAL);

    shader->use();
    glm::mat4 model = glm::translate(glm::mat4(1.0f), camera.GetPosition());
    model = glm::scale(model, glm::vec3(400.0f));
    shader->setMat4("model", model);
    shader->setMat4("view", camera.GetViewMatrix());
    shader->setMat4("projection", projection);
    shader->setVec3("tint", tint);
    shader->setInt("skyTexture", 0);
    tex->Bind(0);

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);

    glDepthFunc(GL_LESS);
    glDepthMask(depthMaskWas);
}
