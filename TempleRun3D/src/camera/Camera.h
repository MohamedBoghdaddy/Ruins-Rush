#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera {
private:
    glm::vec3 position = glm::vec3(0, 5, -15);
    glm::vec3 target = glm::vec3(0, 2, 0);
    glm::vec3 up = glm::vec3(0, 1, 0);

public:
    Camera() = default;

    void SetPosition(const glm::vec3& pos) { position = pos; }
    void SetTarget(const glm::vec3& t) { target = t; }
    void SetUp(const glm::vec3& u) { up = u; }

    glm::vec3 GetPosition() const { return position; }
    glm::vec3 GetTarget() const { return target; }
    glm::vec3 GetUp() const { return up; }

    glm::mat4 GetViewMatrix() const {
        return glm::lookAt(position, target, up);
    }
};
