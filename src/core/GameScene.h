#pragma once

#include <memory>
#include <vector>
#include <random>
#include <glm/glm.hpp>
#include "../gameplay/PlayerActor.h"
#include "../gameplay/AlienActor.h"
#include "../gameplay/Coin.h"
#include "../gameplay/Obstacle.h"
#include "../gameplay/PowerUp.h"
#include "../world/PathSystem.h"

class Shader;
class Camera;
class Texture;
class Skybox;

class GameScene {
private:
    std::shared_ptr<PlayerActor> player;
    std::shared_ptr<AlienActor> alien;
    std::vector<std::shared_ptr<Coin>> coins;
    std::vector<Obstacle> obstacles;
    std::vector<PowerUp> powerUps;
    std::vector<glm::vec3> bungeeSpots; // (pathDistance, lane, unused) markers

    std::shared_ptr<Texture> groundTexture;
    std::shared_ptr<Texture> wallTexture;
    std::shared_ptr<Texture> waterfallTexture;
    std::unique_ptr<Skybox> skybox;

    PathSystem pathSystem;

    float score = 0.0f;
    int coinsCollected = 0;
    float elapsedTime = 0.0f;
    bool gameOver = false;
    bool isNewBest = false;

    // Procedural infinite generation
    float nextSpawnZ = 30.0f;
    std::mt19937 rng{std::random_device{}()};

    // Turn indicator, for the HUD to show "TURN LEFT" / "TURN RIGHT" prompts.
    TurnDir pendingTurn = TurnDir::Straight;
    float distanceToTurn = 999.0f;

    void SpawnSegment();
    void CleanupBehindPlayer();
    void UpdateTurnHandling();
    void RenderPathGeometry(Shader& shader);

public:
    GameScene();
    ~GameScene(); // defined in .cpp where Skybox's full definition is visible

    void Initialize();
    void Update(float deltaTime);
    void Render(Shader& shader, Camera& camera, const glm::mat4& projection);

    float GetScore() const { return score; }
    float GetTime() const { return elapsedTime; }
    float GetDistance() const { return player ? player->GetDistance() : 0.0f; }
    float GetHealth() const { return player ? player->GetHealth() : 0.0f; }
    int GetCoinsCollected() const { return coinsCollected; }
    bool IsGameOver() const { return gameOver; }
    bool IsNewBest() const { return isNewBest; }
    TurnDir GetPendingTurn() const { return pendingTurn; }
    float GetDistanceToTurn() const { return distanceToTurn; }

    std::shared_ptr<PlayerActor> GetPlayer() { return player; }
    std::shared_ptr<AlienActor> GetAlien() { return alien; }
};
