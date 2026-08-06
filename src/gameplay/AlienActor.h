#pragma once

#include "Actor.h"
#include "PlayerActor.h"
#include <algorithm>

class AlienActor : public Actor {
private:
    // The alien is visible right at the start of a run (dramatic reveal),
    // then progressively falls back out of view as the player picks up
    // speed — only rushing back into frame when the player stumbles.
    float startFollowDistance = 9.0f;
    float maxFollowDistance = 34.0f;
    float followDistanceRampTime = 18.0f; // seconds to reach maxFollowDistance
    float sessionTime = 0.0f;

    // Path-relative tracking (mirrors PlayerActor): the alien always mirrors
    // the player's current lane, so only its arc-length position needs to
    // be resolved separately.
    float alienPathDistance = 0.0f;
    float headingDeg = 0.0f;

    // NOTE: exponential smoothing chasing a *moving* target has a steady-state
    // lag of (targetSpeed / followLerpSpeed) beyond the nominal follow
    // distance — keep this high relative to player speed (~14-23) or the
    // alien silently trails much further back than intended.
    float followLerpSpeed = 15.0f;

    float stoppingDistance = 1.0f;
    PlayerActor* target = nullptr;
    float damageDelay = 0.0f;
    float damageCooldown = 0.5f;
    float animTime = 0.0f;

public:
    AlienActor(glm::vec3 pos = glm::vec3(0, 1, 50), PlayerActor* targetPlayer = nullptr)
        : Actor(pos, 0.8f), target(targetPlayer) {
        alienPathDistance = pos.z; // initial spawn expressed as path distance
    }

    void SetTarget(PlayerActor* targetPlayer) { target = targetPlayer; }
    float GetPathDistance() const { return alienPathDistance; }
    float GetHeadingDeg() const { return headingDeg; }

    void SetWorldXZ(float worldX, float worldZ, float heading) {
        position.x = worldX;
        position.z = worldZ;
        headingDeg = heading;
    }

    void SetPathDistance(float d) { alienPathDistance = d; }

    void Update(float deltaTime) override {
        if (!target) return;

        sessionTime += deltaTime;

        if (target->IsStumbling()) {
            // The player just crashed and is staggering — this is the only
            // moment the alien is allowed to actually close the distance and
            // catch them. Closing speed is solved so it reaches the player
            // with a safety margin of stumble time still left (arriving
            // exactly at zero risks a single oversized final step tunneling
            // past the collision radius as IsStumbling() flips off).
            float gap = target->GetPathDistance() - alienPathDistance;
            if (gap > stoppingDistance) {
                float arrivalMargin = 0.35f;
                float remaining = std::max(target->GetStumbleTimeRemaining() - arrivalMargin, 0.2f);
                float requiredClosingSpeed = gap / remaining;
                float chaseSpeed = target->GetForwardSpeed() + requiredClosingSpeed;
                alienPathDistance += chaseSpeed * deltaTime;
                alienPathDistance = std::min(alienPathDistance, target->GetPathDistance());
            }
        } else {
            // Normal running: stay locked to a (growing) trailing gap behind
            // the player rather than physically chasing them, so it can
            // never accidentally overlap/collide during ordinary play.
            float t = std::min(sessionTime / followDistanceRampTime, 1.0f);
            float followDistance = startFollowDistance + (maxFollowDistance - startFollowDistance) * t;

            float followTargetDistance = target->GetPathDistance() - followDistance;
            alienPathDistance += (followTargetDistance - alienPathDistance) * std::min(1.0f, followLerpSpeed * deltaTime);
        }

        // Update damage cooldown
        if (damageDelay > 0) {
            damageDelay -= deltaTime;
        }

        animTime += deltaTime;
    }

    void Draw(Shader& shader) override;

    bool CanDamage() const { return damageDelay <= 0; }

    void ResetDamageCooldown() { damageDelay = damageCooldown; }

    float GetDistanceToPlayer() const {
        if (!target) return 999.0f;
        return glm::distance(position, target->GetPosition());
    }
};
