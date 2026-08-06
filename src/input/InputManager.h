#pragma once
#ifndef INPUTMANAGER_H
#define INPUTMANAGER_H
#include <glm/glm.hpp>
struct GLFWwindow;
class InputManager {
public:
    static void initialize(GLFWwindow* window);
    static void update();
    static void shutdown();
    static bool isKeyPressed(int key);
    static bool isKeyReleased(int key);
    static bool isKeyDown(int key);
    static glm::vec2 getMouseDelta();
    static void resetMouseDelta();
    static glm::vec2 getMousePosition();
    static void onKeyEvent(int key, int action);
    static void onMouseMove(float x, float y);
private:
    static constexpr int MAX_KEYS = 512;
    static bool _keyPressed[MAX_KEYS];
    static bool _keyDown[MAX_KEYS];
    static bool _keyReleased[MAX_KEYS];
    static glm::vec2 _mouseDelta;
    static glm::vec2 _mousePosition;
    static glm::vec2 _lastMousePosition;
};
#endif
