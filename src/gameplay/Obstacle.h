#pragma once

#include <glm/glm.hpp>
#include <memory>

class Shader;
class Texture;
class StaticModel;

enum class ObstacleType {
    Dodge, // full-lane barrier at ground level — must switch lanes
    Jump,  // low barrier — must jump over it
    Duck,  // overhead barrier — must duck under it
};

class Obstacle {
public:
    ObstacleType type;
    int lane;
    float z; // arc-length (path distance) — used for collision/cleanup, NOT world Z
    bool hit = false;

    // Baked once at spawn time from the (possibly turning) path, since the
    // road shape ahead never changes once generated.
    glm::vec3 worldPos{0.0f};
    float headingDeg = 0.0f;

    // Drives the fire obstacle's flicker (flame bob/scale/color pulse).
    // Harmless no-op for the other obstacle types.
    float animTime = 0.0f;

    Obstacle(ObstacleType t, int laneIdx, float zPos)
        : type(t), lane(laneIdx), z(zPos) {}

    void Update(float deltaTime) { animTime += deltaTime; }
    void Draw(Shader& shader) const;
};
