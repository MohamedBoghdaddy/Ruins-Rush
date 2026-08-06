// Temple Run clone — main entry point with full menu flow.

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cmath>
#include "input/InputManager.h"
#include "core/GameScene.h"
#include "core/SaveData.h"
#include "rendering/Shader.h"
#include "camera/Camera.h"
#include "audio/AudioEngine.h"
#include "ui/TextRenderer.h"
#include "world/PathSystem.h"

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;

enum class AppState { MainMenu, Playing, Paused, GameOver };

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    InputManager::onKeyEvent(key, action);
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    InputManager::onMouseMove((float)xpos, (float)ypos);
}

static std::string FormatInt(int v) {
    std::ostringstream oss;
    oss << v;
    return oss.str();
}

// A reusable unit quad (0,0)-(1,1) for drawing solid/translucent UI panels
// (the transparent navbar behind the HUD text).
static unsigned int g_uiVAO = 0, g_uiVBO = 0;
static void InitUIQuad() {
    float verts[] = { 0,0,  1,0,  1,1,  0,0,  1,1,  0,1 };
    glGenVertexArrays(1, &g_uiVAO);
    glGenBuffers(1, &g_uiVBO);
    glBindVertexArray(g_uiVAO);
    glBindBuffer(GL_ARRAY_BUFFER, g_uiVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}
static void DrawUIRect(Shader& uiShader, const glm::mat4& projection,
                        float x, float y, float w, float h, glm::vec4 color) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    uiShader.use();
    uiShader.setMat4("projection", projection);
    uiShader.setVec2("rectPos", glm::vec2(x, y));
    uiShader.setVec2("rectSize", glm::vec2(w, h));
    uiShader.setVec4("color", color);

    glBindVertexArray(g_uiVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
}

int main() {
    std::cout << "=== TEMPLE RUN CLONE ===" << std::endl;
    std::cout << "Initializing..." << std::endl;

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT,
                                          "Temple Run Clone", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to load OpenGL functions" << std::endl;
        return -1;
    }

    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;

    int fbWidth, fbHeight;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    glViewport(0, 0, fbWidth, fbHeight);

    InputManager::initialize(window);
    glfwSetKeyCallback(window, key_callback);
    glfwSetCursorPosCallback(window, mouse_callback);

    SaveData::Instance().Load();
    AudioEngine::Instance().Initialize();

    Camera camera;
    Shader shader("shaders/model.vert", "shaders/model.frag");
    Shader uiShader("shaders/ui.vert", "shaders/ui.frag");
    TextRenderer textRenderer("assets/fonts/Roboto-Bold.ttf", 48);
    InitUIQuad();

    std::unique_ptr<GameScene> scene;
    AppState state = AppState::MainMenu;
    AudioEngine::Instance().PlayMusic("assets/audio/menu.mp3", 0.5f);

    auto startNewRun = [&]() {
        scene = std::make_unique<GameScene>();
        scene->Initialize();
        state = AppState::Playing;
    };

    double lastTime = glfwGetTime();
    int frameCount = 0;
    float currentHeading = 0.0f; // smoothed camera heading, for turning corners

    std::cout << "\n=== READY ===" << std::endl;
    std::cout << "ENTER: Play | A/D: Lanes/Turn | SPACE: Jump | S/Down: Duck | ESC: Pause" << std::endl;

    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        float deltaTime = (float)(currentTime - lastTime);
        lastTime = currentTime;
        if (deltaTime > 0.05f) deltaTime = 0.05f;

        glfwPollEvents();

        // ---- Per-state input & update ----
        switch (state) {
            case AppState::MainMenu:
                if (InputManager::isKeyPressed(GLFW_KEY_ENTER)) {
                    AudioEngine::Instance().StopMusic();
                    startNewRun();
                }
                if (InputManager::isKeyPressed(GLFW_KEY_ESCAPE)) {
                    glfwSetWindowShouldClose(window, true);
                }
                break;

            case AppState::Playing:
                if (InputManager::isKeyPressed(GLFW_KEY_ESCAPE)) {
                    state = AppState::Paused;
                    AudioEngine::Instance().PlayMusic("assets/audio/pause.mp3", 0.4f);
                } else {
                    scene->Update(deltaTime);
                    if (scene->IsGameOver()) {
                        state = AppState::GameOver;
                    }
                }
                break;

            case AppState::Paused:
                if (InputManager::isKeyPressed(GLFW_KEY_ESCAPE)) {
                    state = AppState::Playing;
                    AudioEngine::Instance().PlayMusic("assets/audio/gameplay.mp3", 0.5f);
                }
                if (InputManager::isKeyPressed(GLFW_KEY_Q)) {
                    state = AppState::MainMenu;
                    AudioEngine::Instance().PlayMusic("assets/audio/menu.mp3", 0.5f);
                }
                break;

            case AppState::GameOver:
                if (InputManager::isKeyPressed(GLFW_KEY_ENTER)) {
                    startNewRun();
                }
                if (InputManager::isKeyPressed(GLFW_KEY_M)) {
                    state = AppState::MainMenu;
                    AudioEngine::Instance().PlayMusic("assets/audio/menu.mp3", 0.5f);
                }
                break;
        }

        // ---- Camera follows player, rotating with the road on turns ----
        if (scene && (state == AppState::Playing || state == AppState::Paused || state == AppState::GameOver)) {
            auto player = scene->GetPlayer();
            if (player) {
                glm::vec3 playerPos = player->GetPosition();

                // Smoothly rotate the camera's follow angle toward the
                // player's current heading, rather than snapping instantly,
                // so turns read as a real turn rather than a camera jump-cut.
                float targetHeading = player->GetHeadingDeg();
                float diff = targetHeading - currentHeading;
                while (diff > 180.0f) diff -= 360.0f;
                while (diff < -180.0f) diff += 360.0f;
                currentHeading += diff * std::min(1.0f, 6.0f * deltaTime);

                glm::vec3 backDir = PathSystem::HeadingVector(currentHeading) * -1.0f;
                glm::vec3 forwardDir = PathSystem::HeadingVector(currentHeading);
                glm::vec3 camOffset = backDir * 15.0f + glm::vec3(0, 5, 0);
                glm::vec3 shake(0.0f);

                // Camera shake while the player is staggering from a crash —
                // sells the impact and the alien's lunge as a real event
                // rather than a silent stat change. Suppressed once the run
                // has ended: gameplay Update() (and therefore the stumble
                // timer) freezes on death, so without this guard the shake
                // — and the resulting jitter in the frozen game-over frame —
                // would otherwise persist forever on the game-over screen.
                if (state == AppState::Playing && player->IsStumbling()) {
                    float intensity = player->GetStumbleTimeRemaining() / player->GetStumbleDuration();
                    float t = (float)currentTime * 40.0f;
                    shake = glm::vec3(std::sin(t * 1.3f), std::sin(t * 1.7f), std::sin(t * 0.9f)) * 0.35f * intensity;
                }

                camera.SetPosition(playerPos + camOffset + shake);
                camera.SetTarget(playerPos + forwardDir * 3.0f + glm::vec3(0, 1, 0) + shake * 0.5f);
            }
        }

        // ---- Render 3D scene ----
        glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);

        glm::mat4 projection = glm::perspective(glm::radians(45.0f),
                                                (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT,
                                                0.1f, 1000.0f);

        if (scene) {
            shader.use();
            shader.setMat4("view", camera.GetViewMatrix());
            shader.setMat4("projection", projection);
            // Warm, golden-hour "ancient cinematic" light, angled low.
            shader.setVec3("lightDir", glm::normalize(glm::vec3(-0.5f, -0.85f, 0.35f)));
            shader.setVec3("lightColor", glm::vec3(1.0f, 0.92f, 0.75f));
            shader.setVec3("viewPos", camera.GetPosition());

            scene->Render(shader, camera, projection);
        }

        // ---- Render 2D UI on top ----
        glm::vec3 white(1.0f, 1.0f, 1.0f);
        glm::vec3 gold(1.0f, 0.85f, 0.1f);
        glm::vec3 red(1.0f, 0.3f, 0.3f);
        glm::mat4 uiProjection = glm::ortho(0.0f, (float)WINDOW_WIDTH, 0.0f, (float)WINDOW_HEIGHT);

        if (state == AppState::MainMenu) {
            std::string title = "TEMPLE RUN CLONE";
            float scale = 1.0f;
            float titleW = textRenderer.MeasureWidth(title, scale);
            textRenderer.RenderText(title, (WINDOW_WIDTH - titleW) / 2.0f, 220, scale, gold, WINDOW_WIDTH, WINDOW_HEIGHT);

            std::string play = "Press ENTER to Play";
            float playW = textRenderer.MeasureWidth(play, 0.6f);
            textRenderer.RenderText(play, (WINDOW_WIDTH - playW) / 2.0f, 340, 0.6f, white, WINDOW_WIDTH, WINDOW_HEIGHT);

            std::string best = "Best Distance: " + FormatInt(SaveData::Instance().highScoreDistance) + "m   Coins: " + FormatInt(SaveData::Instance().totalCoins);
            float bestW = textRenderer.MeasureWidth(best, 0.5f);
            textRenderer.RenderText(best, (WINDOW_WIDTH - bestW) / 2.0f, 400, 0.5f, white, WINDOW_WIDTH, WINDOW_HEIGHT);

            std::string controls = "A/D Lanes/Turn   SPACE Jump   S/DOWN Duck   ESC Quit";
            float cW = textRenderer.MeasureWidth(controls, 0.4f);
            textRenderer.RenderText(controls, (WINDOW_WIDTH - cW) / 2.0f, 460, 0.4f, white, WINDOW_WIDTH, WINDOW_HEIGHT);
        }
        else if (state == AppState::Playing || state == AppState::Paused) {
            // Transparent navbar behind the HUD stats, top of screen.
            DrawUIRect(uiShader, uiProjection, 0, WINDOW_HEIGHT - 110, (float)WINDOW_WIDTH, 110,
                       glm::vec4(0.02f, 0.02f, 0.05f, 0.45f));

            textRenderer.RenderText("Distance: " + FormatInt((int)scene->GetDistance()) + "m",
                                     20, 20, 0.5f, white, WINDOW_WIDTH, WINDOW_HEIGHT);
            textRenderer.RenderText("Coins: " + FormatInt(scene->GetCoinsCollected()),
                                     20, 55, 0.5f, gold, WINDOW_WIDTH, WINDOW_HEIGHT);
            textRenderer.RenderText("Score: " + FormatInt((int)scene->GetScore()),
                                     20, 90, 0.5f, white, WINDOW_WIDTH, WINDOW_HEIGHT);

            int totalSeconds = (int)scene->GetTime();
            int mins = totalSeconds / 60;
            int secs = totalSeconds % 60;
            std::ostringstream timeStr;
            timeStr << "Time: " << mins << ":" << std::setfill('0') << std::setw(2) << secs;
            textRenderer.RenderText(timeStr.str(), 320, 20, 0.5f, white, WINDOW_WIDTH, WINDOW_HEIGHT);

            int hp = (int)scene->GetHealth();
            glm::vec3 hpColor = hp > 50 ? white : red;
            textRenderer.RenderText("HP: " + FormatInt(hp),
                                     WINDOW_WIDTH - 160, 20, 0.5f, hpColor, WINDOW_WIDTH, WINDOW_HEIGHT);

            // Turn warning prompt — the real-Temple-Run "swipe now" moment.
            TurnDir pending = scene->GetPendingTurn();
            if (pending != TurnDir::Straight && scene->GetDistanceToTurn() < 18.0f) {
                std::string turnMsg = (pending == TurnDir::Left) ? "<<<  TURN LEFT (A)  <<<" : ">>>  TURN RIGHT (D)  >>>";
                float tw = textRenderer.MeasureWidth(turnMsg, 0.7f);
                float flash = std::abs(std::sin((float)currentTime * 8.0f));
                glm::vec3 turnColor = glm::vec3(1.0f, 0.3f + 0.5f * flash, 0.1f);
                textRenderer.RenderText(turnMsg, (WINDOW_WIDTH - tw) / 2.0f, 200, 0.7f, turnColor, WINDOW_WIDTH, WINDOW_HEIGHT);
            }

            if (state == AppState::Paused) {
                std::string p = "PAUSED";
                float pw = textRenderer.MeasureWidth(p, 1.0f);
                textRenderer.RenderText(p, (WINDOW_WIDTH - pw) / 2.0f, 300, 1.0f, gold, WINDOW_WIDTH, WINDOW_HEIGHT);

                std::string r = "ESC: Resume    Q: Quit to Menu";
                float rw = textRenderer.MeasureWidth(r, 0.5f);
                textRenderer.RenderText(r, (WINDOW_WIDTH - rw) / 2.0f, 360, 0.5f, white, WINDOW_WIDTH, WINDOW_HEIGHT);
            }
        }
        else if (state == AppState::GameOver) {
            std::string over = scene->IsNewBest() ? "NEW BEST!" : "GAME OVER";
            glm::vec3 overColor = scene->IsNewBest() ? gold : red;
            float ow = textRenderer.MeasureWidth(over, 1.0f);
            textRenderer.RenderText(over, (WINDOW_WIDTH - ow) / 2.0f, 220, 1.0f, overColor, WINDOW_WIDTH, WINDOW_HEIGHT);

            std::string stats = "Distance: " + FormatInt((int)scene->GetDistance()) + "m   Coins: " + FormatInt(scene->GetCoinsCollected());
            float sw = textRenderer.MeasureWidth(stats, 0.55f);
            textRenderer.RenderText(stats, (WINDOW_WIDTH - sw) / 2.0f, 300, 0.55f, white, WINDOW_WIDTH, WINDOW_HEIGHT);

            std::string best = "Best: " + FormatInt(SaveData::Instance().highScoreDistance) + "m";
            float bw = textRenderer.MeasureWidth(best, 0.5f);
            textRenderer.RenderText(best, (WINDOW_WIDTH - bw) / 2.0f, 350, 0.5f, gold, WINDOW_WIDTH, WINDOW_HEIGHT);

            std::string retry = "ENTER: Retry    M: Main Menu";
            float rw = textRenderer.MeasureWidth(retry, 0.5f);
            textRenderer.RenderText(retry, (WINDOW_WIDTH - rw) / 2.0f, 420, 0.5f, white, WINDOW_WIDTH, WINDOW_HEIGHT);
        }

        glfwSwapBuffers(window);
        InputManager::update();

        frameCount++;
        if (frameCount % 60 == 0 && state == AppState::Playing) {
            std::cout << "Dist: " << (int)scene->GetDistance() << "m | "
                      << "HP: " << (int)scene->GetHealth() << " | "
                      << "Coins: " << scene->GetCoinsCollected() << " | "
                      << "Score: " << (int)scene->GetScore() << std::endl;
        }
    }

    AudioEngine::Instance().Shutdown();
    InputManager::shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
