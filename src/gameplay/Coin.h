#pragma once

#include "Actor.h"

class Coin : public Actor {
private:
    bool collected = false;
    float rotationSpeed = 180.0f; // degrees per second
    float rotation = 0.0f;
    // `position` holds the baked WORLD position (world coords can curve with
    // a turning path); this tracks arc-length separately so cleanup/collision
    // code can compare progress-along-path instead of raw (non-monotonic on
    // a turn) world Z.
    float pathDistanceMarker = 0.0f;
    int lane = 0; // -1/0/1, same lane-index convention as obstacles/power-ups

public:
    Coin(glm::vec3 pos = glm::vec3(0, 1, 0))
        : Actor(pos, 0.55f) {} // bigger, easier to see and to actually collect

    void SetPathDistanceMarker(float d) { pathDistanceMarker = d; }
    float GetPathDistanceMarker() const { return pathDistanceMarker; }
    void SetLane(int l) { lane = l; }
    int GetLane() const { return lane; }

    void Update(float deltaTime) override {
        if (!collected) {
            rotation += rotationSpeed * deltaTime;
            if (rotation >= 360.0f) rotation -= 360.0f;
        }
    }

    void Draw(Shader& shader) override;

    void Collect() { collected = true; }
    bool IsCollected() const { return collected; }
    float GetRotation() const { return rotation; }
};
