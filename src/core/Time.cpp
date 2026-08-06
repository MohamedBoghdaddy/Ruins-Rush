#include "Time.h"
#include <GLFW/glfw3.h>
#include <algorithm>

double Time::_lastFrameTime = 0.0;
float Time::_deltaTime = 0.0f;
double Time::_elapsedTime = 0.0;
int Time::_frameCount = 0;
bool Time::_isPaused = false;

void Time::init() {
    _lastFrameTime = glfwGetTime();
    _deltaTime = 0.0f;
    _elapsedTime = 0.0;
    _frameCount = 0;
    _isPaused = false;
}

void Time::update() {
    double currentTime = glfwGetTime();
    _deltaTime = static_cast<float>(currentTime - _lastFrameTime);
    const float maxDelta = 0.05f;
    _deltaTime = std::min(_deltaTime, maxDelta);
    if (!_isPaused) _elapsedTime += _deltaTime;
    _lastFrameTime = currentTime;
    _frameCount++;
}

void Time::setPaused(bool paused) { _isPaused = paused; }
float Time::getDeltaTime() { return _isPaused ? 0.0f : _deltaTime; }
double Time::getElapsedTime() { return _elapsedTime; }
int Time::getFrameCount() { return _frameCount; }
float Time::getFrameRate() { return _deltaTime > 0.0f ? 1.0f / _deltaTime : 0.0f; }
