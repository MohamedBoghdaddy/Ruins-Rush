#pragma once
#ifndef APPLICATION_H
#define APPLICATION_H
struct GLFWwindow;
class Application {
public:
    Application();
    ~Application();
    bool initialize(int width = 1920, int height = 1080, const char* title = "TempleRun3D");
    void run();
    void shutdown();
    bool shouldClose() const;
    void close();
    GLFWwindow* getWindow() const { return _window; }
    int getWidth() const { return _width; }
    int getHeight() const { return _height; }
    float getAspectRatio() const;
private:
    void processEvents();
    void update();
    void render();
    GLFWwindow* _window;
    int _width;
    int _height;
    bool _shouldClose;
};
#endif
