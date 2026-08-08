#include "Geometry.h"
#include "Shader.h"
#include "Texture.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <cmath>

unsigned int Geometry::cubeVAO = 0, Geometry::cubeVBO = 0;
unsigned int Geometry::sphereVAO = 0, Geometry::sphereVBO = 0, Geometry::sphereEBO = 0, Geometry::sphereIndexCount = 0;
unsigned int Geometry::cylinderVAO = 0, Geometry::cylinderVBO = 0, Geometry::cylinderEBO = 0, Geometry::cylinderIndexCount = 0;
unsigned int Geometry::planeVAO = 0, Geometry::planeVBO = 0;
unsigned int Geometry::mountainVAO[3] = {0,0,0}, Geometry::mountainVBO[3] = {0,0,0}, Geometry::mountainEBO[3] = {0,0,0};
unsigned int Geometry::mountainIndexCount[3] = {0,0,0};
bool Geometry::cubeInit = false, Geometry::sphereInit = false, Geometry::cylinderInit = false, Geometry::planeInit = false, Geometry::mountainInit = false;
float Geometry::planeLastW = -1, Geometry::planeLastL = -1, Geometry::planeLastTile = -1;

namespace {
    void SetCommonUniforms(Shader& shader, const glm::mat4& model, const glm::vec3& color,
                           std::shared_ptr<Texture> texture) {
        shader.Use();
        shader.SetMat4("model", model);
        shader.setMat3("normalMatrix", glm::inverseTranspose(glm::mat3(model)));
        shader.SetVec3("objectColor", color);
        if (texture) {
            shader.setBool("useTexture", true);
            shader.setInt("diffuseTexture", 0);
            texture->Bind(0);
        } else {
            shader.setBool("useTexture", false);
        }
    }
}

// Each vertex: position(3) normal(3) uv(2) = 8 floats
void Geometry::InitializeCube() {
    // clang-format off
    float v[] = {
        // Front (+Z)
        -0.5f,-0.5f, 0.5f,  0,0,1,  0,0,
         0.5f,-0.5f, 0.5f,  0,0,1,  1,0,
         0.5f, 0.5f, 0.5f,  0,0,1,  1,1,
         0.5f, 0.5f, 0.5f,  0,0,1,  1,1,
        -0.5f, 0.5f, 0.5f,  0,0,1,  0,1,
        -0.5f,-0.5f, 0.5f,  0,0,1,  0,0,
        // Back (-Z)
         0.5f,-0.5f,-0.5f,  0,0,-1, 0,0,
        -0.5f,-0.5f,-0.5f,  0,0,-1, 1,0,
        -0.5f, 0.5f,-0.5f,  0,0,-1, 1,1,
        -0.5f, 0.5f,-0.5f,  0,0,-1, 1,1,
         0.5f, 0.5f,-0.5f,  0,0,-1, 0,1,
         0.5f,-0.5f,-0.5f,  0,0,-1, 0,0,
        // Left (-X)
        -0.5f,-0.5f,-0.5f, -1,0,0,  0,0,
        -0.5f,-0.5f, 0.5f, -1,0,0,  1,0,
        -0.5f, 0.5f, 0.5f, -1,0,0,  1,1,
        -0.5f, 0.5f, 0.5f, -1,0,0,  1,1,
        -0.5f, 0.5f,-0.5f, -1,0,0,  0,1,
        -0.5f,-0.5f,-0.5f, -1,0,0,  0,0,
        // Right (+X)
         0.5f,-0.5f, 0.5f,  1,0,0,  0,0,
         0.5f,-0.5f,-0.5f,  1,0,0,  1,0,
         0.5f, 0.5f,-0.5f,  1,0,0,  1,1,
         0.5f, 0.5f,-0.5f,  1,0,0,  1,1,
         0.5f, 0.5f, 0.5f,  1,0,0,  0,1,
         0.5f,-0.5f, 0.5f,  1,0,0,  0,0,
        // Top (+Y)
        -0.5f, 0.5f, 0.5f,  0,1,0,  0,0,
         0.5f, 0.5f, 0.5f,  0,1,0,  1,0,
         0.5f, 0.5f,-0.5f,  0,1,0,  1,1,
         0.5f, 0.5f,-0.5f,  0,1,0,  1,1,
        -0.5f, 0.5f,-0.5f,  0,1,0,  0,1,
        -0.5f, 0.5f, 0.5f,  0,1,0,  0,0,
        // Bottom (-Y)
        -0.5f,-0.5f,-0.5f,  0,-1,0, 0,0,
         0.5f,-0.5f,-0.5f,  0,-1,0, 1,0,
         0.5f,-0.5f, 0.5f,  0,-1,0, 1,1,
         0.5f,-0.5f, 0.5f,  0,-1,0, 1,1,
        -0.5f,-0.5f, 0.5f,  0,-1,0, 0,1,
        -0.5f,-0.5f,-0.5f,  0,-1,0, 0,0,
    };
    // clang-format on

    glGenVertexArrays(1, &cubeVAO);
    glGenBuffers(1, &cubeVBO);

    glBindVertexArray(cubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);

    GLsizei stride = 8 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Geometry::InitializeSphere() {
    int segments = 24;
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    for (int i = 0; i <= segments; ++i) {
        float lat = glm::pi<float>() * (-0.5f + (float)i / segments);
        float sinLat = sin(lat), cosLat = cos(lat);

        for (int j = 0; j <= segments; ++j) {
            float lng = 2.0f * glm::pi<float>() * (float)j / segments;
            float sinLng = sin(lng), cosLng = cos(lng);

            float x = cosLat * cosLng, y = sinLat, z = cosLat * sinLng;

            vertices.push_back(x * 0.5f);
            vertices.push_back(y * 0.5f);
            vertices.push_back(z * 0.5f);
            // normal == normalized position for a unit sphere
            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);
            vertices.push_back((float)j / segments);
            vertices.push_back((float)i / segments);
        }
    }

    for (int i = 0; i < segments; ++i) {
        for (int j = 0; j < segments; ++j) {
            int a = i * (segments + 1) + j;
            int b = a + segments + 1;
            indices.push_back(a); indices.push_back(b); indices.push_back(a + 1);
            indices.push_back(b); indices.push_back(b + 1); indices.push_back(a + 1);
        }
    }

    sphereIndexCount = (unsigned int)indices.size();

    glGenVertexArrays(1, &sphereVAO);
    glGenBuffers(1, &sphereVBO);
    glGenBuffers(1, &sphereEBO);

    glBindVertexArray(sphereVAO);
    glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sphereEBO);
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

void Geometry::InitializeCylinder() {
    int segments = 24;
    float halfH = 0.5f;
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    auto pushVert = [&](float x, float y, float z, float nx, float ny, float nz, float u, float v) {
        vertices.push_back(x); vertices.push_back(y); vertices.push_back(z);
        vertices.push_back(nx); vertices.push_back(ny); vertices.push_back(nz);
        vertices.push_back(u); vertices.push_back(v);
    };

    // Side wall (two rings, smooth side normals)
    unsigned int sideStart = 0;
    for (int i = 0; i <= segments; ++i) {
        float angle = 2.0f * glm::pi<float>() * i / segments;
        float x = 0.5f * cos(angle), z = 0.5f * sin(angle);
        float nx = cos(angle), nz = sin(angle);
        pushVert(x, halfH, z, nx, 0, nz, (float)i / segments, 1.0f);
        pushVert(x, -halfH, z, nx, 0, nz, (float)i / segments, 0.0f);
    }
    for (int i = 0; i < segments; ++i) {
        unsigned int top1 = sideStart + i * 2;
        unsigned int bot1 = top1 + 1;
        unsigned int top2 = top1 + 2;
        unsigned int bot2 = top1 + 3;
        indices.push_back(top1); indices.push_back(top2); indices.push_back(bot1);
        indices.push_back(top2); indices.push_back(bot2); indices.push_back(bot1);
    }

    // Top cap
    unsigned int topCenterIdx = (unsigned int)(vertices.size() / 8);
    pushVert(0, halfH, 0, 0, 1, 0, 0.5f, 0.5f);
    unsigned int topRingStart = (unsigned int)(vertices.size() / 8);
    for (int i = 0; i <= segments; ++i) {
        float angle = 2.0f * glm::pi<float>() * i / segments;
        float x = 0.5f * cos(angle), z = 0.5f * sin(angle);
        pushVert(x, halfH, z, 0, 1, 0, 0.5f + 0.5f * cos(angle), 0.5f + 0.5f * sin(angle));
    }
    for (int i = 0; i < segments; ++i) {
        indices.push_back(topCenterIdx);
        indices.push_back(topRingStart + i);
        indices.push_back(topRingStart + i + 1);
    }

    // Bottom cap
    unsigned int botCenterIdx = (unsigned int)(vertices.size() / 8);
    pushVert(0, -halfH, 0, 0, -1, 0, 0.5f, 0.5f);
    unsigned int botRingStart = (unsigned int)(vertices.size() / 8);
    for (int i = 0; i <= segments; ++i) {
        float angle = 2.0f * glm::pi<float>() * i / segments;
        float x = 0.5f * cos(angle), z = 0.5f * sin(angle);
        pushVert(x, -halfH, z, 0, -1, 0, 0.5f + 0.5f * cos(angle), 0.5f + 0.5f * sin(angle));
    }
    for (int i = 0; i < segments; ++i) {
        indices.push_back(botCenterIdx);
        indices.push_back(botRingStart + i + 1);
        indices.push_back(botRingStart + i);
    }

    cylinderIndexCount = (unsigned int)indices.size();

    glGenVertexArrays(1, &cylinderVAO);
    glGenBuffers(1, &cylinderVBO);
    glGenBuffers(1, &cylinderEBO);

    glBindVertexArray(cylinderVAO);
    glBindBuffer(GL_ARRAY_BUFFER, cylinderVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cylinderEBO);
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

void Geometry::BuildPlane(float width, float length, float tileSize) {
    if (planeInit && planeLastW == width && planeLastL == length && planeLastTile == tileSize) {
        return;
    }
    if (planeVAO) {
        glDeleteVertexArrays(1, &planeVAO);
        glDeleteBuffers(1, &planeVBO);
    }

    float hw = width * 0.5f;
    float uTile = width / tileSize;
    float vTile = length / tileSize;

    // Two triangles, normal pointing +Y, spans X in [-hw,hw], Z in [0,length]
    float v[] = {
        -hw, 0.0f, 0.0f,      0,1,0,  0.0f,  0.0f,
         hw, 0.0f, 0.0f,      0,1,0,  uTile, 0.0f,
         hw, 0.0f, length,    0,1,0,  uTile, vTile,

         hw, 0.0f, length,    0,1,0,  uTile, vTile,
        -hw, 0.0f, length,    0,1,0,  0.0f,  vTile,
        -hw, 0.0f, 0.0f,      0,1,0,  0.0f,  0.0f,
    };

    glGenVertexArrays(1, &planeVAO);
    glGenBuffers(1, &planeVBO);

    glBindVertexArray(planeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);

    GLsizei stride = 8 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    planeInit = true;
    planeLastW = width; planeLastL = length; planeLastTile = tileSize;
}

void Geometry::DrawCube(const glm::mat4& modelMatrix, Shader& shader, const glm::vec3& color,
                         std::shared_ptr<Texture> texture) {
    if (!cubeInit) { InitializeCube(); cubeInit = true; }
    SetCommonUniforms(shader, modelMatrix, color, texture);
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

void Geometry::DrawSphere(const glm::mat4& modelMatrix, Shader& shader, const glm::vec3& color) {
    if (!sphereInit) { InitializeSphere(); sphereInit = true; }
    SetCommonUniforms(shader, modelMatrix, color, nullptr);
    glBindVertexArray(sphereVAO);
    glDrawElements(GL_TRIANGLES, sphereIndexCount, GL_UNSIGNED_INT, 0);
}

void Geometry::DrawCylinder(const glm::mat4& modelMatrix, Shader& shader, const glm::vec3& color) {
    if (!cylinderInit) { InitializeCylinder(); cylinderInit = true; }
    SetCommonUniforms(shader, modelMatrix, color, nullptr);
    glBindVertexArray(cylinderVAO);
    glDrawElements(GL_TRIANGLES, cylinderIndexCount, GL_UNSIGNED_INT, 0);
}

void Geometry::DrawPlane(const glm::mat4& modelMatrix, Shader& shader, float width, float length,
                          float tileSize, const glm::vec3& color, std::shared_ptr<Texture> texture) {
    BuildPlane(width, length, tileSize);
    SetCommonUniforms(shader, modelMatrix, color, texture);
    glBindVertexArray(planeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

// Builds one jagged mountain-ridge silhouette: a zigzag skyline of peaks at
// varying heights, extruded with some depth so it reads as solid rock rather
// than a paper cutout. All geometry, no textures — pure OpenGL primitives.
void Geometry::BuildMountainVariant(int variant, unsigned int seed) {
    const int peakCount = 10;
    const float totalWidth = 90.0f;
    const float depth = 18.0f;
    const float baseHeight = 22.0f;

    std::vector<float> heights(peakCount + 1);
    unsigned int s = seed;
    auto pseudoRand = [&s]() {
        s = s * 1664525u + 1013904223u;
        return (float)((s >> 8) & 0xFFFFFF) / (float)0xFFFFFF;
    };
    for (int i = 0; i <= peakCount; ++i) {
        heights[i] = baseHeight * (0.45f + pseudoRand() * 0.55f);
    }

    std::vector<float> vertices; // pos(3) normal(3) uv(2)
    std::vector<unsigned int> indices;

    auto pushVert = [&](float x, float y, float z, float nx, float ny, float nz) {
        vertices.push_back(x); vertices.push_back(y); vertices.push_back(z);
        vertices.push_back(nx); vertices.push_back(ny); vertices.push_back(nz);
        vertices.push_back(x / totalWidth + 0.5f); vertices.push_back(y / baseHeight);
    };

    float hw = totalWidth * 0.5f;
    float step = totalWidth / peakCount;

    // Front face (facing -Z, toward the track) as a triangle fan per segment.
    unsigned int frontBase = 0;
    for (int i = 0; i <= peakCount; ++i) {
        float x = -hw + i * step;
        pushVert(x, 0.0f, 0.0f, 0, 0, -1);       // base
        pushVert(x, heights[i], 0.0f, 0, 0, -1); // peak
    }
    for (int i = 0; i < peakCount; ++i) {
        unsigned int b0 = frontBase + i * 2;
        unsigned int p0 = b0 + 1;
        unsigned int b1 = b0 + 2;
        unsigned int p1 = b0 + 3;
        indices.push_back(b0); indices.push_back(b1); indices.push_back(p0);
        indices.push_back(p0); indices.push_back(b1); indices.push_back(p1);
    }

    // Back face (facing +Z), same silhouette, offset by `depth`, reversed winding.
    unsigned int backBase = (unsigned int)(vertices.size() / 8);
    for (int i = 0; i <= peakCount; ++i) {
        float x = -hw + i * step;
        pushVert(x, 0.0f, depth, 0, 0, 1);
        pushVert(x, heights[i], depth, 0, 0, 1);
    }
    for (int i = 0; i < peakCount; ++i) {
        unsigned int b0 = backBase + i * 2;
        unsigned int p0 = b0 + 1;
        unsigned int b1 = b0 + 2;
        unsigned int p1 = b0 + 3;
        indices.push_back(b0); indices.push_back(p0); indices.push_back(b1);
        indices.push_back(p0); indices.push_back(p1); indices.push_back(b1);
    }

    // Top ridge connecting front and back peaks, so it reads as a solid
    // wedge of rock rather than two flat cutouts.
    for (int i = 0; i <= peakCount; ++i) {
        float x = -hw + i * step;
        glm::vec3 n(0, 1, 0);
        pushVert(x, heights[i], 0.0f, n.x, n.y, n.z);
        pushVert(x, heights[i], depth, n.x, n.y, n.z);
    }
    unsigned int topBase = backBase + (peakCount + 1) * 2;
    for (int i = 0; i < peakCount; ++i) {
        unsigned int f0 = topBase + i * 2;
        unsigned int b0f = f0 + 1;
        unsigned int f1 = f0 + 2;
        unsigned int b1f = f0 + 3;
        indices.push_back(f0); indices.push_back(f1); indices.push_back(b0f);
        indices.push_back(b0f); indices.push_back(f1); indices.push_back(b1f);
    }

    mountainIndexCount[variant] = (unsigned int)indices.size();

    glGenVertexArrays(1, &mountainVAO[variant]);
    glGenBuffers(1, &mountainVBO[variant]);
    glGenBuffers(1, &mountainEBO[variant]);

    glBindVertexArray(mountainVAO[variant]);
    glBindBuffer(GL_ARRAY_BUFFER, mountainVBO[variant]);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mountainEBO[variant]);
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

void Geometry::DrawMountainRange(const glm::mat4& modelMatrix, Shader& shader, const glm::vec3& color, int seed) {
    if (!mountainInit) {
        BuildMountainVariant(0, 0xA5A5u);
        BuildMountainVariant(1, 0xC3C3u);
        BuildMountainVariant(2, 0xF1F1u);
        mountainInit = true;
    }
    int variant = ((seed % 3) + 3) % 3;
    SetCommonUniforms(shader, modelMatrix, color, nullptr);
    glBindVertexArray(mountainVAO[variant]);
    glDrawElements(GL_TRIANGLES, mountainIndexCount[variant], GL_UNSIGNED_INT, 0);
}
