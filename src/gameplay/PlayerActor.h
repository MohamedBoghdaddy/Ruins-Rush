#pragma once

#include "Actor.h"
#include "../input/InputManager.h"
#include "../audio/AudioEngine.h"
#include <GLFW/glfw3.h>
#include <algorithm>

class PlayerActor : public Actor {
private:
    float health = 100.0f;
    float maxHealth = 100.0f;
    float baseForwardSpeed = 14.0f;
    float forwardSpeed = 14.0f;
    float jumpForce = 15.0f;
    float gravity = -9.81f;
    bool isGrounded = true;

    // Path-relative movement: `pathDistance` is arc-length travelled along
    // the (possibly turning) road, `laneOffset` is the perpendicular offset
    // from the road's centerline. GameScene resolves these to a world
    // position each frame via PathSystem, so the road can curve freely
    // without this class knowing anything about world-space geometry.
    float pathDistance = 0.0f;
    float laneOffset = 0.0f;
    float headingDeg = 0.0f; // set externally after path resolution

    static constexpr float kLaneWidth = 2.5f;
    // Side pillars are decorative geometry at world x=±5.5 (see GameScene::
    // RenderPathGeometry) with no collision of their own; this hard-caps how
    // far the player's lane offset can drift so they can never be reached,
    // regardless of what the lane math above does.
    static constexpr float kMaxLaneOffset = 3.5f;
    int currentLane = 0; // -1 = left, 0 = center, 1 = right
    float laneLerpSpeed = 10.0f;

    float animTime = 0.0f; // drives the fake run-cycle bob/lean

    // Duck (continuous, held) — for ducking under overhead barriers.
    bool isDucking = false;

    // Power-up state
    float speedBoostTimer = 0.0f;
    float magnetTimer = 0.0f;
    float scoreMultiplierTimer = 0.0f;
    int shieldCharges = 0;

    // Bungee launch: a big vertical impulse (from a bungee obstacle) that
    // briefly overrides normal jump physics for a dramatic launch-and-fall.
    float bungeeTimer = 0.0f;

    // Stumble: a brief speed penalty after hitting an obstacle. This is the
    // ONLY window in which the alien can actually close the gap and catch
    // the player — under normal running it always trails at a safe distance.
    float stumbleTimer = 0.0f;
    static constexpr float kStumbleDuration = 1.1f;

    // Brief post-hit invulnerability. Without this, an obstacle hit and the
    // alien's follow-up lunge could both land within the same fraction of a
    // second (the alien's chase math is tuned to close the gap DURING the
    // stumble window), stacking two damage instances into one "mistake" and
    // making runs end far faster than a single dodge failure should.
    float invulnTimer = 0.0f;
    static constexpr float kInvulnDuration = 0.5f;

public:
    PlayerActor(glm::vec3 pos = glm::vec3(0, 1, 0))
        : Actor(pos, 0.5f) {}

    void Update(float deltaTime) {
        // Lane switching: edge-triggered so one key press = one lane shift.
        if (InputManager::isKeyPressed(GLFW_KEY_A)) {
            currentLane = std::max(currentLane - 1, -1);
        }
        if (InputManager::isKeyPressed(GLFW_KEY_D)) {
            currentLane = std::min(currentLane + 1, 1);
        }

        float targetOffset = currentLane * kLaneWidth;
        laneOffset += (targetOffset - laneOffset) * std::min(1.0f, laneLerpSpeed * deltaTime);
        // Hard safety clamp: the corridor's side pillars sit at world x=±5.5
        // and are purely decorative (no collision volume of their own), so
        // the ONLY thing keeping the player from visually clipping through
        // them is this lane math never producing an offset that large.
        // Clamp explicitly rather than relying on that as an emergent
        // property of currentLane's [-1,1] range, so it holds even if that
        // range or kLaneWidth ever changes.
        laneOffset = std::clamp(laneOffset, -kMaxLaneOffset, kMaxLaneOffset);

        // Jump (edge-triggered so holding space doesn't bunny-hop every frame)
        if (InputManager::isKeyPressed(GLFW_KEY_SPACE) && isGrounded && !isDucking) {
            velocity.y = jumpForce;
            isGrounded = false;
            AudioEngine::Instance().PlaySFX("assets/audio/jump.wav");
        }

        // Duck: held continuously (S or Down arrow). Can't duck mid-air.
        isDucking = isGrounded && (InputManager::isKeyDown(GLFW_KEY_S) || InputManager::isKeyDown(GLFW_KEY_DOWN));

        // Power-up / status timers
        if (speedBoostTimer > 0) speedBoostTimer -= deltaTime;
        if (magnetTimer > 0) magnetTimer -= deltaTime;
        if (scoreMultiplierTimer > 0) scoreMultiplierTimer -= deltaTime;
        if (stumbleTimer > 0) stumbleTimer -= deltaTime;
        if (bungeeTimer > 0) bungeeTimer -= deltaTime;
        if (invulnTimer > 0) invulnTimer -= deltaTime;

        float speedMultiplier = speedBoostTimer > 0 ? 1.6f : 1.0f;
        if (stumbleTimer > 0) speedMultiplier *= 0.25f; // stagger from a crash
        forwardSpeed = baseForwardSpeed * speedMultiplier;

        // Auto-forward motion, now along the path's arc length rather than
        // literal world Z — this is what makes turns "just work".
        pathDistance += forwardSpeed * deltaTime;

        // Gravity
        if (!isGrounded) {
            velocity.y += gravity * deltaTime;
        }
        position.y += velocity.y * deltaTime;

        // Ground collision
        if (position.y <= 1.0f) {
            position.y = 1.0f;
            velocity.y = 0;
            isGrounded = true;
        }

        animTime += deltaTime * (isGrounded ? 1.0f : 0.0f);
    }

    void Draw(Shader& shader) override;

    // Returns true if damage was actually applied (false if absorbed by a
    // shield, or no-op'd by post-hit invulnerability).
    bool TakeDamage(float damage) {
        if (invulnTimer > 0) return false;
        if (shieldCharges > 0) {
            shieldCharges--;
            return false;
        }
        health -= damage;
        if (health < 0) health = 0;
        invulnTimer = kInvulnDuration;
        return true;
    }

    void SetBaseSpeed(float speed) { baseForwardSpeed = speed; }
    float GetBaseSpeed() const { return baseForwardSpeed; }
    float GetForwardSpeed() const { return forwardSpeed; }

    void ApplySpeedBoost(float duration) { speedBoostTimer = duration; }
    void ApplyMagnet(float duration) { magnetTimer = duration; }
    void ApplyScoreMultiplier(float duration) { scoreMultiplierTimer = duration; }
    void AddShield() { shieldCharges = std::min(shieldCharges + 1, 3); }
    void TriggerStumble() { stumbleTimer = kStumbleDuration; }
    bool IsStumbling() const { return stumbleTimer > 0; }
    float GetStumbleTimeRemaining() const { return stumbleTimer; }
    float GetStumbleDuration() const { return kStumbleDuration; }

    // Bungee launch: big upward+forward impulse, briefly airborne with extra hang time.
    void TriggerBungeeLaunch() {
        velocity.y = jumpForce * 1.8f;
        isGrounded = false;
        bungeeTimer = 1.2f;
        AudioEngine::Instance().PlaySFX("assets/audio/jump.wav");
    }
    bool IsBungeeLaunching() const { return bungeeTimer > 0; }

    bool HasMagnet() const { return magnetTimer > 0; }
    bool HasScoreMultiplier() const { return scoreMultiplierTimer > 0; }
    bool HasSpeedBoost() const { return speedBoostTimer > 0; }
    int GetShieldCharges() const { return shieldCharges; }

    float GetHealth() const { return health; }
    float GetMaxHealth() const { return maxHealth; }
    float GetDistance() const { return pathDistance; }
    float GetPathDistance() const { return pathDistance; }
    float GetLaneOffset() const { return laneOffset; }
    float GetHeadingDeg() const { return headingDeg; }
    bool IsAlive() const { return health > 0; }
    float GetAnimTime() const { return animTime; }
    bool IsGrounded() const { return isGrounded; }
    bool IsDucking() const { return isDucking; }
    bool IsJumping() const { return !isGrounded; }
    int GetLane() const { return currentLane; }
    float GetJumpHeight() const { return position.y - 1.0f; }

    // Called by GameScene once per frame, after Update(), with the resolved
    // world-space X/Z from PathSystem (Y is left alone — it's driven by the
    // jump/gravity physics above, independent of road curvature).
    void SetWorldXZ(float worldX, float worldZ, float heading) {
        position.x = worldX;
        position.z = worldZ;
        headingDeg = heading;
    }
};
