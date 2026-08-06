#include "Game.h"
#include <iostream>

Game::Game() : _state(GameState::MainMenu), _app(nullptr) {}
Game::~Game() { shutdown(); }

bool Game::initialize(Application& app) {
    _app = &app;
    std::cout << "[Game] Initialized" << std::endl;
    return true;
}

void Game::update() {
    switch (_state) {
        case GameState::MainMenu: break;
        case GameState::Playing: break;
        case GameState::Paused: break;
        case GameState::GameOver: break;
    }
}

void Game::render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Game::shutdown() { std::cout << "[Game] Shutdown" << std::endl; }

void Game::setState(GameState state) {
    if (_state != state) _state = state;
}
