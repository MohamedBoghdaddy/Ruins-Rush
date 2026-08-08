#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <random>

enum class TurnDir { Straight, Left, Right };

struct PathSegment {
    float startDistance;  // cumulative arc-length at the start of this segment
    float length;
    glm::vec3 startPos;   // world position at the start of this segment
    float headingDeg;     // facing direction of travel along this segment (0/90/180/270)
    TurnDir turnAtEnd = TurnDir::Straight; // turn required to continue into the next segment
    bool turnResolved = false;            // whether the player already turned correctly here
};

// Procedurally generates an infinite path made of straight segments joined by
// 90-degree left/right turns — this is what makes the track feel like a real
// temple run instead of one endless straight corridor.
class PathSystem {
public:
    PathSystem();

    // Ensures segments exist up to at least `distance` + lookahead.
    void EnsureGeneratedUpTo(float distance);

    // Resolves an arc-length distance to a world position + heading, walking
    // through whatever turns lie between 0 and `distance`.
    glm::vec3 EvaluatePosition(float distance) const;
    float EvaluateHeadingDeg(float distance) const;

    // Finds the segment containing this distance (for turn-input checks).
    const PathSegment* GetSegmentAt(float distance) const;
    PathSegment* GetSegmentAtMutable(float distance);

    // For rendering: iterate all currently-generated segments and draw
    // whichever overlap the visible range.
    const std::vector<PathSegment>& GetSegments() const { return segments; }

    static glm::vec3 HeadingVector(float headingDeg);
    static glm::vec3 PerpendicularVector(float headingDeg); // "right" vector relative to heading

private:
    std::vector<PathSegment> segments;
    std::mt19937 rng{12345u}; // fixed seed: reproducible-but-still-varied layout
    float generatedUpTo = 0.0f;

    // Anti-spiral guard: too many consecutive turns in the same rotational
    // direction curls the corridor back on itself, which can visually
    // overlap the (non-collidable, purely decorative) mountains/pillars
    // from an earlier segment with the current one. Track the streak so
    // GenerateNextSegment can force a break once it gets too long.
    TurnDir lastNonStraightTurn = TurnDir::Straight;
    int sameDirStreak = 0;

    void GenerateNextSegment();
};
