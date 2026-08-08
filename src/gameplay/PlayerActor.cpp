#include "PlayerActor.h"
#include "../rendering/Shader.h"
#include "../rendering/Geometry.h"
#include "../rendering/StaticModel.h"
#include "../rendering/Texture.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

namespace {
    const float kTargetHeight = 2.0f; // desired in-game height, in world units
}

void PlayerActor::Draw(Shader& shader) {
    static std::shared_ptr<StaticModel> model = StaticModel::Load("assets/models/character.fbx");
    static std::shared_ptr<Texture> texture = Texture::Load("assets/textures/colormap.png");

    glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), position);
    modelMatrix = glm::rotate(modelMatrix, glm::radians(GetHeadingDeg()), glm::vec3(0, 1, 0));

    // Tint: slight gold flash while a shield or multiplier is active, so the
    // player reads as "buffed" without needing a separate particle system.
    // A stumble flashes red instead, overriding other tints — it's the most
    // urgent state to communicate.
    glm::vec3 tint(1.0f, 1.0f, 1.0f);
    if (IsStumbling()) {
        float flash = std::abs(std::sin(GetStumbleTimeRemaining() * 25.0f));
        tint = glm::vec3(1.0f, 0.5f + 0.5f * (1.0f - flash), 0.5f + 0.5f * (1.0f - flash));
    }
    else if (GetShieldCharges() > 0) tint = glm::vec3(0.7f, 0.9f, 1.3f); // cool blue-white
    else if (HasScoreMultiplier()) tint = glm::vec3(1.3f, 1.2f, 0.6f); // warm gold

    if (model) {
        float scaleFactor = kTargetHeight / model->GetHeight();
        glm::vec3 c = model->GetCenter();
        float minY = c.y - model->GetHeight() * 0.5f;

        if (IsStumbling()) {
            // Real stagger: the run-cycle bob is replaced with a violent,
            // decaying stumble — a hard backward-and-sideways lurch that
            // settles down as the stumble window ends, so getting caught
            // reads as an actual physical hit rather than a stat change.
            float duration = GetStumbleDuration();
            float elapsed = duration - GetStumbleTimeRemaining();
            float t = elapsed / duration; // 0 at impact -> 1 as it ends
            float decay = 1.0f - t;

            float shakeFreq = 30.0f;
            float lurchBack = -18.0f * decay;                      // pitched backward from the hit
            float wobbleSide = std::sin(elapsed * shakeFreq) * 10.0f * decay; // side-to-side shake
            float dropY = -0.25f * decay;                           // knocked down slightly
            float staggerBackZ = -0.4f * decay;

            modelMatrix = glm::translate(modelMatrix, glm::vec3(0.0f, dropY, staggerBackZ));
            modelMatrix = glm::rotate(modelMatrix, glm::radians(lurchBack), glm::vec3(1, 0, 0));
            modelMatrix = glm::rotate(modelMatrix, glm::radians(wobbleSide), glm::vec3(0, 0, 1));
        } else {
            // Fake run-cycle: quick vertical bob + a slight forward/back lean,
            // driven by animTime (paused while airborne so jumps read cleanly).
            float bob = std::abs(std::sin(animTime * 10.0f)) * 0.12f;
            float lean = std::sin(animTime * 10.0f) * 6.0f; // degrees

            modelMatrix = glm::translate(modelMatrix, glm::vec3(0.0f, bob, 0.0f));
            modelMatrix = glm::rotate(modelMatrix, glm::radians(lean), glm::vec3(1, 0, 0));
        }

        // Duck: squash vertically and drop down so the silhouette visibly
        // crouches under overhead barriers.
        float duckScale = IsDucking() ? 0.55f : 1.0f;

        modelMatrix = glm::scale(modelMatrix, glm::vec3(scaleFactor, scaleFactor * duckScale, scaleFactor));
        modelMatrix = glm::translate(modelMatrix, glm::vec3(-c.x, -minY, -c.z));
        model->Draw(shader, modelMatrix, tint, texture);
    } else {
        modelMatrix = glm::scale(modelMatrix, glm::vec3(0.6f, 1.0f, 0.6f));
        Geometry::DrawCube(modelMatrix, shader, glm::vec3(0.2f, 0.8f, 0.2f));
    }
}
