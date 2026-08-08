#include "PowerUp.h"
#include "../rendering/Shader.h"
#include "../rendering/Geometry.h"
#include "../rendering/StaticModel.h"
#include <glm/gtc/matrix_transform.hpp>

glm::vec3 PowerUp::ColorFor(PowerUpType t) {
    switch (t) {
        case PowerUpType::Magnet:     return glm::vec3(0.85f, 0.15f, 0.15f); // red magnet
        case PowerUpType::Shield:     return glm::vec3(0.2f, 0.6f, 1.0f);    // blue shield
        case PowerUpType::Multiplier: return glm::vec3(1.0f, 0.85f, 0.0f);   // gold star
        case PowerUpType::SpeedBoost: return glm::vec3(0.2f, 1.0f, 0.4f);   // green bolt
        case PowerUpType::Bungee:     return glm::vec3(0.8f, 0.55f, 0.2f);  // tan rope/handle
    }
    return glm::vec3(1.0f);
}

void PowerUp::Draw(Shader& shader) const {
    if (collected) return;

    if (type == PowerUpType::Bungee) {
        // A dangling rope + handle hanging from an unseen anchor overhead —
        // distinct silhouette from the other pickups since grabbing it does
        // something very different (a big scripted launch, not a timed buff).
        glm::mat4 rope = glm::translate(glm::mat4(1.0f), worldPos + glm::vec3(0, 3.2f, 0));
        rope = glm::scale(rope, glm::vec3(0.12f, 3.2f, 0.12f));
        Geometry::DrawCylinder(rope, shader, glm::vec3(0.4f, 0.25f, 0.1f));

        glm::mat4 handle = glm::translate(glm::mat4(1.0f), worldPos + glm::vec3(0, 1.6f, 0));
        handle = glm::rotate(handle, glm::radians(spinAngle), glm::vec3(0, 1, 0));
        handle = glm::scale(handle, glm::vec3(0.5f));
        Geometry::DrawSphere(handle, shader, ColorFor(type));
        return;
    }

    // The other power-up types share the one real pickup model available
    // (a shield mesh), tinted per-type so they stay visually distinguishable.
    static std::shared_ptr<StaticModel> shieldModel = StaticModel::Load("assets/models/powerups/shield.3ds");

    if (shieldModel) {
        float targetHeight = 0.9f;
        float scaleFactor = targetHeight / shieldModel->GetHeight();
        // Same footprint safeguard as obstacles — the shield mesh is wide
        // relative to its height, so a height-driven scale alone can blow
        // the power-up icon up to several times the intended pickup size.
        constexpr float kMaxFootprintRadius = 0.6f;
        if (scaleFactor * shieldModel->GetBoundingRadius() > kMaxFootprintRadius) {
            scaleFactor = kMaxFootprintRadius / shieldModel->GetBoundingRadius();
        }
        glm::vec3 c = shieldModel->GetCenter();
        float minY = c.y - shieldModel->GetHeight() * 0.5f;

        glm::mat4 model = glm::translate(glm::mat4(1.0f), worldPos + glm::vec3(0, 1.6f, 0));
        model = glm::rotate(model, glm::radians(spinAngle), glm::vec3(0, 1, 0));
        model = glm::scale(model, glm::vec3(scaleFactor));
        model = glm::translate(model, glm::vec3(-c.x, -minY, -c.z));

        shieldModel->Draw(shader, model, ColorFor(type), nullptr);
    } else {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), worldPos + glm::vec3(0, 1.6f, 0));
        model = glm::rotate(model, glm::radians(spinAngle), glm::vec3(0, 1, 0));
        model = glm::scale(model, glm::vec3(0.6f));
        Geometry::DrawCube(model, shader, ColorFor(type));
    }
}
