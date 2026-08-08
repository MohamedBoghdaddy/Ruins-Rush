#pragma once
#ifndef GAMECONFIG_H
#define GAMECONFIG_H

struct GameConfig {
    float laneWidth = 2.5f;
    float laneSpacing = 2.5f;
    float laneChangeSpeed = 10.0f;
    float initialWorldSpeed = 8.0f;
    float maximumWorldSpeed = 24.0f;
    float speedIncreasePerSecond = 0.15f;
    float jumpVelocity = 8.5f;
    float gravity = -22.0f;
    float obstacleMinSpacing = 14.0f;
    float obstacleMaxSpacing = 28.0f;
    float coinRotationSpeed = 120.0f;
    float cameraFollowDistance = 5.0f;
    float cameraHeight = 2.0f;
    int coinPoints = 25;
};

#endif
