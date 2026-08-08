#include "Obstacle.h"
#include "../rendering/Shader.h"
#include "../rendering/Geometry.h"
#include "../rendering/StaticModel.h"
#include "../rendering/Texture.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

namespace {
    // Draws a loaded model centered/pivoted at its base, scaled to targetHeight,
    // at `worldPos`, rotated to face `headingDeg` (the road's direction at
    // that point) plus an additional cosmetic spin. Returns false if the
    // model failed to load so the caller can fall back to a primitive.
    bool DrawPivotedModel(std::shared_ptr<StaticModel> model, std::shared_ptr<Texture> texture,
                          Shader& shader, const glm::vec3& worldPos, float groundYOffset,
                          float targetHeight, const glm::vec3& tint,
                          float headingDeg, float extraSpinDeg = 0.0f) {
        if (!model) return false;

        float scaleFactor = targetHeight / model->GetHeight();
        // Scaling uniformly to hit a target HEIGHT assumes a roughly
        // isotropic model. Some source meshes (e.g. the lava/fire mesh) are
        // actually wide and flat, so a height-driven scale can blow their
        // horizontal footprint out to many times the corridor's width. Cap
        // the footprint by the model's own bounding radius so nothing can
        // visually swallow the whole road, even if that means it undershoots
        // the requested height for unusually wide/flat source meshes.
        constexpr float kMaxFootprintRadius = 2.0f;
        if (scaleFactor * model->GetBoundingRadius() > kMaxFootprintRadius) {
            scaleFactor = kMaxFootprintRadius / model->GetBoundingRadius();
        }
        glm::vec3 c = model->GetCenter();
        float minY = c.y - model->GetHeight() * 0.5f;

        glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(worldPos.x, groundYOffset, worldPos.z));
        m = glm::rotate(m, glm::radians(headingDeg + extraSpinDeg), glm::vec3(0, 1, 0));
        m = glm::scale(m, glm::vec3(scaleFactor));
        m = glm::translate(m, glm::vec3(-c.x, -minY, -c.z));

        model->Draw(shader, m, tint, texture);
        return true;
    }

    // Procedural fire animation: the fire.3ds mesh itself is a static
    // lava/ember-bed shape with no built-in animation, so the actual
    // "flame" look comes from a handful of small elongated blobs stacked
    // on top of it that bob, stretch, and shift color independently —
    // enough flicker variety to read as fire despite being simple
    // primitives, without needing a texture/particle system.
    void DrawFireFlicker(Shader& shader, const glm::vec3& worldPos, float animTime, float phaseSeed) {
        constexpr int kTongues = 4;
        for (int i = 0; i < kTongues; ++i) {
            float phase = phaseSeed + (float)i * 1.57f;

            // Position each tongue at a different spot within the flame
            // bed, and let it dance up/down independently. The fire mesh's
            // own crater/lava-bed shape occupies roughly y=0..1.5 (it's
            // scaled to a 1.5 target height), so the tongues need to sit
            // near its rim and rise above it — placed low, they end up
            // hidden inside the solid mesh instead of reading as flame.
            float ox = std::sin(phase * 0.6f) * 0.45f;
            float oz = std::cos(phase * 0.8f) * 0.4f;
            float bob = 0.18f + 0.12f * std::sin(animTime * 6.0f + phase);
            float baseY = 1.1f + i * 0.15f;

            // Stretch/squash so it reads as a licking flame rather than a
            // rigid blob, and vary width slightly per-tongue too.
            float stretch = 1.3f + 0.5f * std::sin(animTime * 9.0f + phase * 1.3f);
            float width = 0.28f - i * 0.03f;

            // Flicker between a hot yellow core and a deeper orange-red,
            // independently per tongue so they don't pulse in lockstep.
            float colorT = 0.5f + 0.5f * std::sin(animTime * 7.0f + phase * 2.1f);
            glm::vec3 hot(1.0f, 0.95f, 0.35f);
            glm::vec3 cool(0.95f, 0.35f, 0.05f);
            glm::vec3 flameColor = glm::mix(cool, hot, colorT);

            glm::mat4 m = glm::translate(glm::mat4(1.0f), worldPos + glm::vec3(ox, baseY + bob, oz));
            m = glm::scale(m, glm::vec3(width, 0.5f * stretch, width));
            Geometry::DrawSphere(m, shader, flameColor);
        }
    }

    // No tree model was available among the reference assets, so a simple
    // procedural tree (trunk + canopy) fills the same "full-lane obstacle"
    // role as the rock, for visual variety along the track.
    void DrawTree(Shader& shader, const glm::vec3& worldPos) {
        // Huge trees — a real obstacle you must weave around, not decoration.
        glm::mat4 trunk = glm::translate(glm::mat4(1.0f), worldPos + glm::vec3(0, 1.6f, 0));
        trunk = glm::scale(trunk, glm::vec3(0.7f, 3.2f, 0.7f));
        Geometry::DrawCube(trunk, shader, glm::vec3(0.35f, 0.22f, 0.12f));

        glm::mat4 canopyLow = glm::translate(glm::mat4(1.0f), worldPos + glm::vec3(0, 3.8f, 0));
        canopyLow = glm::scale(canopyLow, glm::vec3(3.6f, 2.4f, 3.6f));
        Geometry::DrawSphere(canopyLow, shader, glm::vec3(0.16f, 0.42f, 0.15f));

        glm::mat4 canopyHigh = glm::translate(glm::mat4(1.0f), worldPos + glm::vec3(0, 5.2f, 0));
        canopyHigh = glm::scale(canopyHigh, glm::vec3(2.5f, 2.0f, 2.5f));
        Geometry::DrawSphere(canopyHigh, shader, glm::vec3(0.22f, 0.5f, 0.18f));
    }
}

void Obstacle::Draw(Shader& shader) const {
    if (hit) return;

    glm::mat4 model;

    switch (type) {
        case ObstacleType::Dodge: {
            // Full-lane barrier at ground level — must switch lanes.
            // Deterministically alternates between a rock and a tree per
            // obstacle (based on its own position) for visual variety along
            // the track, rather than a random pick that changes every frame.
            bool useTree = ((int)(z * 7) + lane * 13) % 2 == 0;

            if (useTree) {
                DrawTree(shader, worldPos);
                break;
            }

            static std::shared_ptr<StaticModel> rockModel = StaticModel::Load("assets/models/obstacles/rock.3ds");
            static std::shared_ptr<Texture> rockTexture = Texture::Load("assets/models/obstacles/rock_diffuse.bmp");

            bool drawn = DrawPivotedModel(rockModel, rockTexture, shader, worldPos, 0.0f,
                                          3.2f, glm::vec3(1.0f), headingDeg,
                                          (float)((lane * 37 + (int)(z * 3)) % 360));
            if (!drawn) {
                model = glm::translate(glm::mat4(1.0f), worldPos + glm::vec3(0, 1.4f, 0));
                model = glm::rotate(model, glm::radians(headingDeg), glm::vec3(0, 1, 0));
                model = glm::scale(model, glm::vec3(3.6f, 2.8f, 1.3f));
                Geometry::DrawCube(model, shader, glm::vec3(0.45f, 0.32f, 0.22f));
            }
            break;
        }
        case ObstacleType::Jump: {
            // Low flame burst — must jump over it. Kept lower/wider (not
            // scaled up as aggressively as the others) so jumping over it
            // stays fair even as huge obstacles are the norm elsewhere.
            static std::shared_ptr<StaticModel> fireModel = StaticModel::Load("assets/models/obstacles/fire.3ds");
            static std::shared_ptr<Texture> fireTexture = Texture::Load("assets/models/obstacles/fire_diffuse.bmp");

            bool drawn = DrawPivotedModel(fireModel, fireTexture, shader, worldPos, 0.0f,
                                          1.5f, glm::vec3(1.3f, 0.9f, 0.7f), headingDeg);
            if (!drawn) {
                model = glm::translate(glm::mat4(1.0f), worldPos + glm::vec3(0, 0.35f, 0));
                model = glm::rotate(model, glm::radians(headingDeg), glm::vec3(0, 1, 0));
                model = glm::scale(model, glm::vec3(3.2f, 0.7f, 0.8f));
                Geometry::DrawCube(model, shader, glm::vec3(0.85f, 0.5f, 0.15f));
            }
            DrawFireFlicker(shader, worldPos, animTime, (float)(lane * 13 + (int)(z * 5) % 97));
            break;
        }
        case ObstacleType::Duck: {
            // Overhead hanging rock — must duck under it. Reuses the rock
            // model (tinted darker) suspended at head height instead of a
            // second dedicated mesh.
            static std::shared_ptr<StaticModel> rockModel = StaticModel::Load("assets/models/obstacles/rock.3ds");
            static std::shared_ptr<Texture> rockTexture = Texture::Load("assets/models/obstacles/rock_diffuse.bmp");

            bool drawn = DrawPivotedModel(rockModel, rockTexture, shader, worldPos, 1.6f,
                                          2.2f, glm::vec3(0.55f, 0.5f, 0.55f), headingDeg, 180.0f);
            if (!drawn) {
                model = glm::translate(glm::mat4(1.0f), worldPos + glm::vec3(0, 1.9f, 0));
                model = glm::rotate(model, glm::radians(headingDeg), glm::vec3(0, 1, 0));
                model = glm::scale(model, glm::vec3(3.2f, 0.7f, 0.8f));
                Geometry::DrawCube(model, shader, glm::vec3(0.8f, 0.15f, 0.15f));
            }
            break;
        }
    }
}
