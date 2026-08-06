#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <memory>

class Shader;
class Texture;

class Geometry {
public:
    static void DrawCube(const glm::mat4& modelMatrix, Shader& shader,
                        const glm::vec3& color = glm::vec3(1, 1, 1),
                        std::shared_ptr<Texture> texture = nullptr);

    static void DrawSphere(const glm::mat4& modelMatrix, Shader& shader,
                          const glm::vec3& color = glm::vec3(1, 1, 0));

    static void DrawCylinder(const glm::mat4& modelMatrix, Shader& shader,
                            const glm::vec3& color = glm::vec3(0, 1, 0));

    // A flat XZ-plane of the given world-space width/length, UVs tiled so
    // 1 texture repeat covers `tileSize` world units.
    static void DrawPlane(const glm::mat4& modelMatrix, Shader& shader,
                          float width, float length, float tileSize,
                          const glm::vec3& color, std::shared_ptr<Texture> texture = nullptr);

    // A procedurally-generated jagged mountain ridge (real geometry, not a
    // texture) — a zigzag skyline extruded with some depth. `seed` picks
    // between a handful of baked-in silhouettes so repeated instances along
    // the track don't look identical.
    static void DrawMountainRange(const glm::mat4& modelMatrix, Shader& shader,
                                  const glm::vec3& color, int seed = 0);

private:
    static unsigned int cubeVAO, cubeVBO;
    static unsigned int sphereVAO, sphereVBO, sphereEBO, sphereIndexCount;
    static unsigned int cylinderVAO, cylinderVBO, cylinderEBO, cylinderIndexCount;
    static unsigned int planeVAO, planeVBO;
    static unsigned int mountainVAO[3], mountainVBO[3], mountainEBO[3], mountainIndexCount[3];
    static bool cubeInit, sphereInit, cylinderInit, planeInit, mountainInit;
    static float planeLastW, planeLastL, planeLastTile;

    static void InitializeCube();
    static void InitializeSphere();
    static void InitializeCylinder();
    static void BuildPlane(float width, float length, float tileSize);
    static void BuildMountainVariant(int variant, unsigned int seed);
};
