#include "AlienActor.h"
#include "../rendering/Shader.h"
#include "../rendering/Geometry.h"
#include "../rendering/StaticModel.h"
#include "../rendering/Texture.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

namespace {
    const float kTargetHeight = 2.4f;
}

void AlienActor::Draw(Shader& shader) {
    static std::shared_ptr<StaticModel> model = StaticModel::Load("assets/models/alien_real.obj");
    static std::shared_ptr<Texture> texture = Texture::Load("assets/textures/alien.png");

    glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), position);

    if (model) {
        float scaleFactor = kTargetHeight / model->GetHeight();
        glm::vec3 c = model->GetCenter();
        float minY = c.y - model->GetHeight() * 0.5f;

        float bob = std::abs(std::sin(animTime * 11.0f)) * 0.14f;
        float spin = animTime * 40.0f; // slow menacing rotation, it's a UFO-like alien craft

        modelMatrix = glm::translate(modelMatrix, glm::vec3(0.0f, bob + 0.3f, 0.0f));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(spin), glm::vec3(0, 1, 0));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(scaleFactor));
        modelMatrix = glm::translate(modelMatrix, glm::vec3(-c.x, -minY, -c.z));
        model->Draw(shader, modelMatrix, glm::vec3(1.0f, 0.6f, 1.0f), texture); // faint purple tint over its own texture
    } else {
        modelMatrix = glm::scale(modelMatrix, glm::vec3(1.2f, 1.8f, 1.2f));
        Geometry::DrawCylinder(modelMatrix, shader, glm::vec3(0.55f, 0.05f, 0.75f));
    }
}
