#include "InputManager.h"
#include <GLFW/glfw3.h>
#include <cstring>

bool InputManager::_keyPressed[InputManager::MAX_KEYS];
bool InputManager::_keyDown[InputManager::MAX_KEYS];
bool InputManager::_keyReleased[InputManager::MAX_KEYS];
glm::vec2 InputManager::_mouseDelta(0.0f);
glm::vec2 InputManager::_mousePosition(0.0f);
glm::vec2 InputManager::_lastMousePosition(0.0f);

void InputManager::initialize(GLFWwindow* window) {
    std::memset(_keyPressed, 0, sizeof(_keyPressed));
    std::memset(_keyDown, 0, sizeof(_keyDown));
    std::memset(_keyReleased, 0, sizeof(_keyReleased));
}

void InputManager::update() {
    std::memset(_keyPressed, 0, sizeof(_keyPressed));
    std::memset(_keyReleased, 0, sizeof(_keyReleased));
    _mouseDelta = glm::vec2(0.0f);
}

void InputManager::shutdown() {}
bool InputManager::isKeyPressed(int key) { return key >= 0 && key < MAX_KEYS ? _keyPressed[key] : false; }
bool InputManager::isKeyReleased(int key) { return key >= 0 && key < MAX_KEYS ? _keyReleased[key] : false; }
bool InputManager::isKeyDown(int key) { return key >= 0 && key < MAX_KEYS ? _keyDown[key] : false; }
glm::vec2 InputManager::getMouseDelta() { return _mouseDelta; }
void InputManager::resetMouseDelta() { _mouseDelta = glm::vec2(0.0f); }
glm::vec2 InputManager::getMousePosition() { return _mousePosition; }

void InputManager::onKeyEvent(int key, int action) {
    if (key < 0 || key >= MAX_KEYS) return;
    if (action == GLFW_PRESS) {
        _keyPressed[key] = true;
        _keyDown[key] = true;
    } else if (action == GLFW_RELEASE) {
        _keyReleased[key] = true;
        _keyDown[key] = false;
    }
}

void InputManager::onMouseMove(float x, float y) {
    _mousePosition = glm::vec2(x, y);
    _mouseDelta = _mousePosition - _lastMousePosition;
    _lastMousePosition = _mousePosition;
}
