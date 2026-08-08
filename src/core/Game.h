#pragma once
#ifndef GAME_H
#define GAME_H
#include "GameState.h"
#include "GameConfig.h"
#include <memory>
class Application;
class Game {
public:
    Game();
    ~Game();
    bool initialize(Application& app);
    void update();
    void render();
    void shutdown();
    GameState getState() const { return _state; }
    void setState(GameState state);
    const GameConfig& getConfig() const { return _config; }
private:
    GameState _state;
    GameConfig _config;
    Application* _app;
};
#endif
