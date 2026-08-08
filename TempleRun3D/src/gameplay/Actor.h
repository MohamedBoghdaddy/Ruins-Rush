#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <memory>

class Shader;

class Actor {
public:
    glm::vec3 position;
    glm::vec3 velocity;
    glm::vec3 scale;

    float boundingRadius = 0.5f;

    Actor(glm::vec3 pos = glm::vec3(0), float radius = 0.5f)
        : position(pos), velocity(glm::vec3(0)), scale(glm::vec3(1)),
          boundingRadius(radius) {}

    virtual ~Actor() = default;

    virtual void Update(float deltaTime) {
        position += velocity * deltaTime;
    }

    virtual void Draw(Shader& shader) = 0;

    glm::vec3 GetPosition() const { return position; }
    void SetPosition(const glm::vec3& pos) { position = pos; }

    float GetRadius() const { return boundingRadius; }
};
