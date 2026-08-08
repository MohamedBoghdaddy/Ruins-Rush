#include "GameScene.h"
#include "SaveData.h"
#include "../input/InputManager.h"
#include "../rendering/Shader.h"
#include "../rendering/Geometry.h"
#include "../rendering/Texture.h"
#include "../rendering/Skybox.h"
#include "../camera/Camera.h"
#include "../audio/AudioEngine.h"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <algorithm>

namespace {
    constexpr float kLaneWidth = 2.5f;
    constexpr float kZoneLength = 500.0f; // meters per environment theme
}

GameScene::GameScene() {
    player = std::make_shared<PlayerActor>(glm::vec3(0, 1, 0));
    // Alien spawns BEHIND the player (negative path distance) and chases
    // forward along the path — not ahead of it, which would put them on a
    // head-on collision course.
    alien = std::make_shared<AlienActor>(glm::vec3(0, 1, -25), player.get());
}

GameScene::~GameScene() = default;

void GameScene::Initialize() {
    groundTexture = Texture::Load("assets/textures/ground.png");
    wallTexture = Texture::Load("assets/textures/wall.png");
    waterfallTexture = Texture::Load("assets/textures/skybox/ocean.png");

    skybox = std::make_unique<Skybox>();
    skybox->AddZone("assets/textures/skybox/ocean.png");    // "day" — bright open water/sky
    skybox->AddZone("assets/textures/skybox/desert.png");   // sahara
    skybox->AddZone("assets/textures/skybox/mountain.png"); // mountains
    skybox->AddZone("assets/textures/skybox/night.jpg");    // night

    coins.clear();
    obstacles.clear();
    powerUps.clear();
    nextSpawnZ = 30.0f;

    // Pre-seed the first stretch so it isn't empty at the very start.
    for (int i = 0; i < 5; ++i) {
        SpawnSegment();
    }

    score = 0.0f;
    coinsCollected = 0;
    elapsedTime = 0.0f;
    gameOver = false;
    isNewBest = false;

    AudioEngine::Instance().PlayMusic("assets/audio/gameplay.mp3", 0.5f);
}

void GameScene::SpawnSegment() {
    pathSystem.EnsureGeneratedUpTo(nextSpawnZ + 20.0f);

    std::uniform_int_distribution<int> laneDist(-1, 1);
    std::uniform_int_distribution<int> roll100(0, 99);
    std::uniform_int_distribution<int> obstacleCountDist(1, 3);
    std::uniform_real_distribution<float> gapJitter(-5.0f, 7.0f);

    float difficultyT = std::min(elapsedTime / 90.0f, 1.0f); // 0..1 over ~90s

    // Chaotic cluster: 1-3 obstacles in different lanes near this distance,
    // never blocking all 3 lanes so there's always a way through.
    int obstacleCount = std::min(obstacleCountDist(rng), 2);
    std::vector<int> usedLanes;

    for (int k = 0; k < obstacleCount; ++k) {
        int lane = laneDist(rng);
        if (std::find(usedLanes.begin(), usedLanes.end(), lane) != usedLanes.end()) continue;

        float zHere = nextSpawnZ + k * (3.0f + gapJitter(rng) * 0.3f);

        ObstacleType obType;
        int r = roll100(rng);
        if (difficultyT < 0.15f || r < 45) obType = ObstacleType::Dodge;
        else if (r < 72) obType = ObstacleType::Jump;
        else obType = ObstacleType::Duck;

        Obstacle obs(obType, lane, zHere);
        glm::vec3 basePos = pathSystem.EvaluatePosition(zHere);
        float heading = pathSystem.EvaluateHeadingDeg(zHere);
        glm::vec3 perp = PathSystem::PerpendicularVector(heading);
        obs.worldPos = basePos + perp * (lane * kLaneWidth);
        obs.headingDeg = heading;
        obstacles.push_back(obs);
        usedLanes.push_back(lane);
    }

    // Coins: chaotic pattern in a lane the obstacles didn't block — a
    // straight run, a zigzag between two lanes, or a single lone coin.
    int coinLane = laneDist(rng);
    int guard = 0;
    while (std::find(usedLanes.begin(), usedLanes.end(), coinLane) != usedLanes.end() && guard++ < 5) {
        coinLane = laneDist(rng);
    }

    int pattern = roll100(rng) % 3;
    int coinCount = (pattern == 2) ? 1 : 5;
    int altLane = (coinLane == 0) ? (roll100(rng) < 50 ? -1 : 1) : 0;

    for (int i = 0; i < coinCount; ++i) {
        float cz = nextSpawnZ - 8.0f + i * 3.0f;
        int cl = (pattern == 1 && i % 2 == 1) ? altLane : coinLane;

        glm::vec3 basePos = pathSystem.EvaluatePosition(cz);
        float heading = pathSystem.EvaluateHeadingDeg(cz);
        glm::vec3 perp = PathSystem::PerpendicularVector(heading);
        glm::vec3 worldPos = basePos + perp * (cl * kLaneWidth) + glm::vec3(0, 1.5f, 0);

        auto coin = std::make_shared<Coin>(worldPos);
        coin->SetPathDistanceMarker(cz);
        coin->SetLane(cl);
        coins.push_back(coin);
    }

    // Occasional power-up in a free lane (now includes Bungee).
    if (roll100(rng) < 22) {
        int puLane = laneDist(rng);
        PowerUpType puType;
        int puRoll = roll100(rng) % 5;
        switch (puRoll) {
            case 0: puType = PowerUpType::Magnet; break;
            case 1: puType = PowerUpType::Shield; break;
            case 2: puType = PowerUpType::Multiplier; break;
            case 3: puType = PowerUpType::SpeedBoost; break;
            default: puType = PowerUpType::Bungee; break;
        }

        float puz = nextSpawnZ + 10.0f;
        glm::vec3 basePos = pathSystem.EvaluatePosition(puz);
        float heading = pathSystem.EvaluateHeadingDeg(puz);
        glm::vec3 perp = PathSystem::PerpendicularVector(heading);

        PowerUp pu(puType, puLane, puz);
        pu.worldPos = basePos + perp * (puLane * kLaneWidth);
        powerUps.push_back(pu);
    }

    // Gap between clusters shrinks as difficulty rises, plus random jitter
    // so it never feels metronomic.
    float gap = 24.0f - difficultyT * 10.0f + gapJitter(rng);
    nextSpawnZ += std::max(gap, 12.0f);
}

void GameScene::CleanupBehindPlayer() {
    float cutoff = player->GetDistance() - 15.0f;

    coins.erase(std::remove_if(coins.begin(), coins.end(),
        [&](const std::shared_ptr<Coin>& c) { return c->GetPathDistanceMarker() < cutoff || c->IsCollected(); }),
        coins.end());

    obstacles.erase(std::remove_if(obstacles.begin(), obstacles.end(),
        [&](const Obstacle& o) { return o.z < cutoff; }),
        obstacles.end());

    powerUps.erase(std::remove_if(powerUps.begin(), powerUps.end(),
        [&](const PowerUp& p) { return p.z < cutoff || p.collected; }),
        powerUps.end());
}

void GameScene::UpdateTurnHandling() {
    PathSegment* seg = pathSystem.GetSegmentAtMutable(player->GetPathDistance());
    if (!seg || seg->turnAtEnd == TurnDir::Straight || seg->turnResolved) {
        pendingTurn = TurnDir::Straight;
        distanceToTurn = 999.0f;
        return;
    }

    float segEnd = seg->startDistance + seg->length;
    distanceToTurn = segEnd - player->GetPathDistance();
    pendingTurn = seg->turnAtEnd;

    bool correctKeyPressed =
        (seg->turnAtEnd == TurnDir::Left && InputManager::isKeyPressed(GLFW_KEY_A)) ||
        (seg->turnAtEnd == TurnDir::Right && InputManager::isKeyPressed(GLFW_KEY_D));

    if (correctKeyPressed) {
        seg->turnResolved = true;
    } else if (distanceToTurn <= 0.0f) {
        // Missed the turn entirely — crash into the wall at the bend.
        seg->turnResolved = true;
        bool tookDamage = player->TakeDamage(35.0f);
        player->TriggerStumble();
        if (tookDamage) {
            AudioEngine::Instance().PlaySFX("assets/audio/rock.wav");
            std::cout << "Missed the turn! Health: " << player->GetHealth() << std::endl;
        }
    }
}

void GameScene::Update(float deltaTime) {
    if (gameOver) return;

    elapsedTime += deltaTime;

    // Difficulty ramp: base run speed climbs over time, capping out so it
    // stays winnable-feeling rather than impossible.
    float newBaseSpeed = 14.0f + std::min(elapsedTime * 0.12f, 9.0f);
    player->SetBaseSpeed(newBaseSpeed);

    player->Update(deltaTime);
    alien->Update(deltaTime);

    // Keep procedurally generating ahead of the player.
    pathSystem.EnsureGeneratedUpTo(player->GetPathDistance() + 90.0f);
    while (player->GetDistance() + 90.0f > nextSpawnZ) {
        SpawnSegment();
    }
    CleanupBehindPlayer();

    // Resolve world-space positions from arc-length + lane offset — this is
    // what makes the road able to turn while everything else "just follows".
    {
        float heading = pathSystem.EvaluateHeadingDeg(player->GetPathDistance());
        glm::vec3 basePos = pathSystem.EvaluatePosition(player->GetPathDistance());
        glm::vec3 perp = PathSystem::PerpendicularVector(heading);
        glm::vec3 worldPos = basePos + perp * player->GetLaneOffset();
        player->SetWorldXZ(worldPos.x, worldPos.z, heading);
    }
    {
        float heading = pathSystem.EvaluateHeadingDeg(alien->GetPathDistance());
        glm::vec3 basePos = pathSystem.EvaluatePosition(alien->GetPathDistance());
        glm::vec3 perp = PathSystem::PerpendicularVector(heading);
        // The alien always mirrors the player's current lane offset.
        glm::vec3 worldPos = basePos + perp * player->GetLaneOffset();
        alien->SetWorldXZ(worldPos.x, worldPos.z, heading);
    }

    UpdateTurnHandling();

    // Alien collision (shield absorbs it silently)
    float distToAlien = glm::distance(player->GetPosition(), alien->GetPosition());
    if (distToAlien < (player->GetRadius() + alien->GetRadius()) && alien->CanDamage()) {
        bool tookDamage = player->TakeDamage(25.0f);
        alien->ResetDamageCooldown();
        if (tookDamage) {
            AudioEngine::Instance().PlaySFX("assets/audio/fire.wav");
            std::cout << "Alien hit! Health: " << player->GetHealth() << std::endl;
        } else {
            AudioEngine::Instance().PlaySFX("assets/audio/shield.wav");
        }
    }

    // Coins: lane-index + path-distance pickup, matching the same instant
    // check obstacles/power-ups use. (Previously this compared raw Euclidean
    // distance against the player's *smoothed* visual lane offset, which
    // lags a lane-switch by a few frames — at full run speed that lag alone
    // could carry the player past a coin's z-window before the pickup
    // radius was ever satisfied, causing missed coins that had nothing to
    // do with the player's actual lane choice.)
    float magnetRadius = 8.0f;
    for (auto& coin : coins) {
        if (coin->IsCollected()) continue;
        float dz = std::abs(coin->GetPathDistanceMarker() - player->GetDistance());
        bool inMagnetRange = player->HasMagnet() && dz < magnetRadius;
        bool inLane = coin->GetLane() == player->GetLane() && dz < 1.4f;
        if (inLane || inMagnetRange) {
            coin->Collect();
            coinsCollected++;
            score += player->HasScoreMultiplier() ? 20.0f : 10.0f;
            AudioEngine::Instance().PlaySFX("assets/audio/coin.wav");
        }
    }
    for (auto& coin : coins) coin->Update(deltaTime);

    // Power-ups
    for (auto& pu : powerUps) {
        pu.Update(deltaTime);
        if (pu.collected) continue;
        if (pu.lane != player->GetLane()) continue;
        if (std::abs(pu.z - player->GetDistance()) < 1.3f) {
            pu.collected = true;
            switch (pu.type) {
                case PowerUpType::Magnet: player->ApplyMagnet(8.0f); break;
                case PowerUpType::Shield: player->AddShield(); break;
                case PowerUpType::Multiplier: player->ApplyScoreMultiplier(10.0f); break;
                case PowerUpType::SpeedBoost: player->ApplySpeedBoost(5.0f); break;
                case PowerUpType::Bungee: player->TriggerBungeeLaunch(); break;
            }
            AudioEngine::Instance().PlaySFX("assets/audio/shield.wav");
        }
    }

    // Obstacle collisions — each type has its own "how to avoid it" check.
    for (auto& obs : obstacles) {
        obs.Update(deltaTime);
        if (obs.hit) continue;
        if (obs.lane != player->GetLane()) continue;
        if (std::abs(player->GetDistance() - obs.z) >= 1.4f) continue;

        bool avoided = false;
        switch (obs.type) {
            case ObstacleType::Dodge: avoided = false; break; // can only be avoided by lane choice, already filtered above
            case ObstacleType::Jump:  avoided = player->GetJumpHeight() > 0.5f; break;
            case ObstacleType::Duck:  avoided = player->IsDucking(); break;
        }

        if (!avoided) {
            obs.hit = true;
            bool tookDamage = player->TakeDamage(20.0f);
            player->TriggerStumble(); // brief stagger — the alien's only window to catch up
            if (tookDamage) {
                AudioEngine::Instance().PlaySFX("assets/audio/rock.wav");
                std::cout << "Hit an obstacle! Health: " << player->GetHealth() << std::endl;
            } else {
                AudioEngine::Instance().PlaySFX("assets/audio/shield.wav");
            }
        } else {
            obs.hit = true; // cleared — remove so it doesn't linger visually
        }
    }

    // Lose condition
    if (player->GetHealth() <= 0) {
        gameOver = true;
        score += player->GetDistance();
        isNewBest = SaveData::Instance().ReportRun((int)player->GetDistance(), coinsCollected);
        AudioEngine::Instance().PlaySFX("assets/audio/fall.wav");
        AudioEngine::Instance().StopMusic();
        std::cout << "GAME OVER! Distance: " << (int)player->GetDistance()
                  << " Coins: " << coinsCollected << std::endl;
    }
}

void GameScene::RenderPathGeometry(Shader& shader) {
    float playerDist = player->GetPathDistance();
    float renderStart = playerDist - 40.0f;
    float renderEnd = playerDist + 160.0f;

    int segIndex = 0;
    for (const PathSegment& seg : pathSystem.GetSegments()) {
        float segEnd = seg.startDistance + seg.length;
        if (segEnd < renderStart || seg.startDistance > renderEnd) { segIndex++; continue; }

        glm::mat4 segTransform = glm::translate(glm::mat4(1.0f), seg.startPos);
        segTransform = glm::rotate(segTransform, glm::radians(seg.headingDeg), glm::vec3(0, 1, 0));

        // Ground strip for this segment (local space: X = width, Z = 0..length).
        Geometry::DrawPlane(segTransform, shader, 10.0f, seg.length, 4.0f, glm::vec3(1.0f), groundTexture);

        // Pillars flanking the path.
        for (float lz = 6.0f; lz < seg.length; lz += 12.0f) {
            glm::mat4 leftPillar = glm::translate(segTransform, glm::vec3(-5.5f, 2.5f, lz));
            leftPillar = glm::scale(leftPillar, glm::vec3(1.2f, 5.0f, 1.2f));
            Geometry::DrawCube(leftPillar, shader, glm::vec3(1.0f), wallTexture);

            glm::mat4 rightPillar = glm::translate(segTransform, glm::vec3(5.5f, 2.5f, lz));
            rightPillar = glm::scale(rightPillar, glm::vec3(1.2f, 5.0f, 1.2f));
            Geometry::DrawCube(rightPillar, shader, glm::vec3(1.0f), wallTexture);
        }

        // Ancient mountains flanking the whole valley — real OpenGL geometry,
        // procedurally generated, one per side per segment. They turn with
        // the path since they're parented to the segment's own transform.
        glm::mat4 leftMountain = glm::translate(segTransform, glm::vec3(-62.0f, 0.0f, seg.length * 0.5f - 10.0f));
        Geometry::DrawMountainRange(leftMountain, shader, glm::vec3(0.32f, 0.28f, 0.3f), segIndex * 2);

        glm::mat4 rightMountain = glm::translate(segTransform, glm::vec3(62.0f, 0.0f, seg.length * 0.5f - 10.0f));
        rightMountain = glm::rotate(rightMountain, glm::radians(180.0f), glm::vec3(0, 1, 0));
        Geometry::DrawMountainRange(rightMountain, shader, glm::vec3(0.35f, 0.3f, 0.33f), segIndex * 2 + 1);

        // A waterfall cascading down one mountain flank every few segments —
        // simple translucent tinted geometry rather than an animated texture.
        if (segIndex % 3 == 0) {
            glm::mat4 waterfall = glm::translate(segTransform, glm::vec3(-54.0f, 12.0f, seg.length * 0.5f));
            waterfall = glm::scale(waterfall, glm::vec3(3.0f, 24.0f, 1.0f));
            Geometry::DrawCube(waterfall, shader, glm::vec3(0.75f, 0.88f, 0.95f));
        }

        segIndex++;
    }
}

void GameScene::Render(Shader& shader, Camera& camera, const glm::mat4& projection) {
    if (skybox) {
        skybox->Draw(camera, projection, player->GetDistance(), kZoneLength);
    }

    RenderPathGeometry(shader);

    for (auto& obs : obstacles) obs.Draw(shader);
    for (auto& pu : powerUps) pu.Draw(shader);

    player->Draw(shader);
    alien->Draw(shader);

    for (auto& coin : coins) {
        if (!coin->IsCollected()) coin->Draw(shader);
    }
}
