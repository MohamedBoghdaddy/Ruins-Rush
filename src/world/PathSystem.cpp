#include "PathSystem.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <algorithm>

namespace {
    float NormalizeHeading(float deg) {
        float d = std::fmod(deg, 360.0f);
        if (d < 0) d += 360.0f;
        return d;
    }
}

glm::vec3 PathSystem::HeadingVector(float headingDeg) {
    float rad = glm::radians(headingDeg);
    // heading 0 = +Z (forward), 90 = +X (right turn), 180 = -Z, 270 = -X (left turn)
    return glm::vec3(std::sin(rad), 0.0f, std::cos(rad));
}

glm::vec3 PathSystem::PerpendicularVector(float headingDeg) {
    // "Right" relative to the direction of travel, used for lane offsets.
    // World screen-right at heading 0 is -X (see HeadingVector/camera
    // convention notes in GenerateNextSegment), so this must be heading-90,
    // not heading+90 — otherwise pressing D shifts the player to the lane
    // that reads as "left" on screen.
    return HeadingVector(headingDeg - 90.0f);
}

PathSystem::PathSystem() {
    PathSegment first;
    first.startDistance = 0.0f;
    first.length = 45.0f; // calm straight start before any turns
    first.startPos = glm::vec3(0.0f);
    first.headingDeg = 0.0f;
    first.turnAtEnd = TurnDir::Straight;
    segments.push_back(first);
    generatedUpTo = first.length;

    // Second segment also straight, so the player has time to get oriented
    // before the first turn shows up.
    GenerateNextSegment();
}

void PathSystem::GenerateNextSegment() {
    PathSegment& prev = segments.back();
    float prevEndDistance = prev.startDistance + prev.length;
    glm::vec3 prevEndPos = prev.startPos + HeadingVector(prev.headingDeg) * prev.length;

    // NOTE: with this engine's coordinate/camera convention, the world "right"
    // direction at heading 0 is -X (screen-right = cross(forward, up) = -X),
    // so a Right turn must ADD -90 (not +90) to bend the path that way on
    // screen; Left must add +90. (Previously swapped, which made the on-
    // screen turn direction the opposite of the "TURN LEFT/RIGHT" prompt.)
    float newHeading = prev.headingDeg;
    if (prev.turnAtEnd == TurnDir::Left) newHeading = NormalizeHeading(prev.headingDeg + 90.0f);
    else if (prev.turnAtEnd == TurnDir::Right) newHeading = NormalizeHeading(prev.headingDeg - 90.0f);

    PathSegment next;
    next.startDistance = prevEndDistance;
    next.startPos = prevEndPos;
    next.headingDeg = newHeading;

    std::uniform_real_distribution<float> lengthDist(28.0f, 50.0f);
    next.length = lengthDist(rng);

    // Decide whether THIS new segment ends in a turn. Keep the first couple
    // of segments straight (handled by the constructor), then chaotically
    // mix in turns from here on — never two turns back-to-back with too
    // short a straight run, so there's always a moment to react.
    if (segments.size() < 2) {
        next.turnAtEnd = TurnDir::Straight;
    } else {
        std::uniform_int_distribution<int> roll(0, 99);
        int r = roll(rng);
        if (r < 45) next.turnAtEnd = TurnDir::Straight;
        else if (r < 72) next.turnAtEnd = TurnDir::Left;
        else next.turnAtEnd = TurnDir::Right;

        // Three or more turns in the same direction in a row curls the
        // corridor back into a loop, which can overlap earlier decorative
        // geometry (mountains/pillars have no collision, so it just reads
        // as walking through a mountain). Force a straight run to break it.
        if (next.turnAtEnd != TurnDir::Straight && next.turnAtEnd == lastNonStraightTurn && sameDirStreak >= 2) {
            next.turnAtEnd = TurnDir::Straight;
        }
    }

    if (next.turnAtEnd == TurnDir::Straight) {
        sameDirStreak = 0;
    } else if (next.turnAtEnd == lastNonStraightTurn) {
        sameDirStreak++;
    } else {
        lastNonStraightTurn = next.turnAtEnd;
        sameDirStreak = 1;
    }

    segments.push_back(next);
    generatedUpTo = next.startDistance + next.length;
}

void PathSystem::EnsureGeneratedUpTo(float distance) {
    while (generatedUpTo < distance + 120.0f) {
        GenerateNextSegment();
    }
}

const PathSegment* PathSystem::GetSegmentAt(float distance) const {
    for (int i = (int)segments.size() - 1; i >= 0; --i) {
        if (distance >= segments[i].startDistance) return &segments[i];
    }
    return segments.empty() ? nullptr : &segments[0];
}

PathSegment* PathSystem::GetSegmentAtMutable(float distance) {
    for (int i = (int)segments.size() - 1; i >= 0; --i) {
        if (distance >= segments[i].startDistance) return &segments[i];
    }
    return segments.empty() ? nullptr : &segments[0];
}

glm::vec3 PathSystem::EvaluatePosition(float distance) const {
    const PathSegment* seg = GetSegmentAt(distance);
    if (!seg) return glm::vec3(0.0f);
    float localDist = distance - seg->startDistance;
    // Only clamp the upper bound. Distances before the very first segment
    // (e.g. the alien's initial spawn behind the player, at a negative arc
    // length) must extrapolate backward along segment 0's heading instead
    // of collapsing to the path's start — otherwise the alien and player
    // both resolve to the exact same world position at the start of a run.
    localDist = std::min(localDist, seg->length);
    return seg->startPos + HeadingVector(seg->headingDeg) * localDist;
}

float PathSystem::EvaluateHeadingDeg(float distance) const {
    const PathSegment* seg = GetSegmentAt(distance);
    return seg ? seg->headingDeg : 0.0f;
}
