#include "Application.h"
#include "Game.h"
#include "Time.h"
#include "../input/InputManager.h"
#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include <iostream>

Application* g_application = nullptr;

void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    if (g_application) glViewport(0, 0, width, height);
}

Application::Application() : _window(nullptr), _width(1920), _height(1080), _shouldClose(false) {}
Application::~Application() { shutdown(); }

bool Application::initialize(int width, int height, const char* title) {
    std::cout << "[App] Initializing GLFW..." << std::endl;
    if (!glfwInit()) return false;
    
    _width = width;
    _height = height;
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    _window = glfwCreateWindow(_width, _height, title, nullptr, nullptr);
    if (!_window) {
        glfwTerminate();
        return false;
    }
    
    glfwMakeContextCurrent(_window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        glfwDestroyWindow(_window);
        glfwTerminate();
        return false;
    }
    
    glViewport(0, 0, _width, _height);
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    
    g_application = this;
    glfwSetFramebufferSizeCallback(_window, framebufferSizeCallback);
    
    Time::init();
    InputManager::initialize(_window);
    
    std::cout << "[App] Initialized. OpenGL " << glGetString(GL_VERSION) << std::endl;
    return true;
}

void Application::run() {
    Game game;
    if (!game.initialize(*this)) return;
    
    while (!glfwWindowShouldClose(_window) && !_shouldClose) {
        Time::update();
        InputManager::update();
        game.update();
        game.render();
        glfwSwapBuffers(_window);
        glfwPollEvents();
    }
    
    game.shutdown();
}

void Application::shutdown() {
    if (_window) { glfwDestroyWindow(_window); _window = nullptr; }
    glfwTerminate();
}

bool Application::shouldClose() const { return _shouldClose || glfwWindowShouldClose(_window); }
void Application::close() { _shouldClose = true; }
float Application::getAspectRatio() const { return _height > 0 ? (float)_width / _height : 1.0f; }
