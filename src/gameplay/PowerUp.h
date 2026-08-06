#pragma once

#include <glm/glm.hpp>

class Shader;

enum class PowerUpType {
    Magnet,
    Shield,
    Multiplier,
    SpeedBoost,
    Bungee, // launches the player into a big scripted jump arc
};

class PowerUp {
public:
    PowerUpType type;
    int lane;
    float z; // arc-length (path distance) — used for collision/cleanup, NOT world Z
    bool collected = false;
    float spinAngle = 0.0f;

    // Baked once at spawn time from the (possibly turning) path.
    glm::vec3 worldPos{0.0f};

    PowerUp(PowerUpType t, int laneIdx, float zPos)
        : type(t), lane(laneIdx), z(zPos) {}

    void Update(float deltaTime) { spinAngle += deltaTime * 120.0f; }
    void Draw(Shader& shader) const;

    static glm::vec3 ColorFor(PowerUpType t);
};
