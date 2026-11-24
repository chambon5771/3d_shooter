#include "Window.hpp"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Map.hpp"
#include "Projectile.hpp"
#include "Player.hpp"
#include "Bot.hpp"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <chrono>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <algorithm>

// ==========================================
// СОСТОЯНИЯ ИГРЫ
// ==========================================
enum class GameState {
    MainMenu,
    Playing
};

// ==========================================
// ШЕЙДЕРЫ ДЛЯ 3D МИРА (ИНСТАНСИНГ + ЦВЕТА)
// ==========================================
const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aInstancePos;
layout (location = 2) in vec3 aInstanceColor;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
out vec3 vColor;
void main() {
    vec3 worldPos = aPos + aInstancePos;
    gl_Position = projection * view * model * vec4(worldPos, 1.0);
    vColor = aInstanceColor;
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
in vec3 vColor;
out vec4 FragColor;
void main() { FragColor = vec4(vColor, 1.0); }
)";

// ==========================================
// ШЕЙДЕР ДЛЯ ОБЪЕКТОВ (ВРАГИ И ПУЛИ)
// ==========================================
const char* objectVertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() { gl_Position = projection * view * model * vec4(aPos, 1.0); }
)";

const char* objectFragmentShaderSource = R"(
#version 330 core
uniform vec3 objectColor;
out vec4 FragColor;
void main() { FragColor = vec4(objectColor, 1.0); }
)";

// ==========================================
// ШЕЙДЕР ДЛЯ UI (ПРИЦЕЛ И КНОПКИ)
// ==========================================
const char* uiVertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
void main() { gl_Position = vec4(aPos, 1.0); }
)";

const char* uiFragmentShaderSource = R"(
#version 330 core
uniform vec4 uiColor;
out vec4 FragColor;
void main() { FragColor = uiColor; }
)";

int main() {
    try {
        Engine::Window window(1280, 720, "3D Shooter | Endless Frostpunk");
        glEnable(GL_DEPTH_TEST);

        Engine::Shader shader(vertexShaderSource, fragmentShaderSource);
        Engine::Shader objectShader(objectVertexShaderSource, objectFragmentShaderSource);
        Engine::Shader uiShader(uiVertexShaderSource, uiFragmentShaderSource);

        Engine::Map map;
        
        // Вершины куба
        float vertices[] = {
            -0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f,  0.5f,  0.5f, -0.5f,
             0.5f,  0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f, -0.5f, -0.5f,
            -0.5f, -0.5f,  0.5f,  0.5f, -0.5f,  0.5f,  0.5f,  0.5f,  0.5f,
             0.5f,  0.5f,  0.5f, -0.5f,  0.5f,  0.5f, -0.5f, -0.5f,  0.5f,
            -0.5f,  0.5f,  0.5f, -0.5f,  0.5f, -0.5f, -0.5f, -0.5f, -0.5f,
            -0.5f, -0.5f, -0.5f, -0.5f, -0.5f,  0.5f, -0.5f,  0.5f, -0.5f,
             0.5f,  0.5f,  0.5f,  0.5f,  0.5f, -0.5f,  0.5f, -0.5f, -0.5f,
             0.5f, -0.5f, -0.5f,  0.5f, -0.5f,  0.5f,  0.5f,  0.5f,  0.5f,
            -0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f,  0.5f, -0.5f,  0.5f,
             0.5f, -0.5f,  0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f, -0.5f,
            -0.5f,  0.5f, -0.5f,  0.5f,  0.5f, -0.5f,  0.5f,  0.5f,  0.5f,
             0.5f,  0.5f,  0.5f, -0.5f,  0.5f,  0.5f, -0.5f,  0.5f, -0.5f
        };

        // === ИНИЦИАЛИЗАЦИЯ КАРТЫ (ИНСТАНСИНГ) ===
        unsigned int mapVAO, mapVBO, instancePosVBO, instanceColorVBO;
        glGenVertexArrays(1, &mapVAO);
        glGenBuffers(1, &mapVBO);
        glGenBuffers(1, &instancePosVBO);
        glGenBuffers(1, &instanceColorVBO);
        glBindVertexArray(mapVAO);

        glBindBuffer(GL_ARRAY_BUFFER, mapVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // Блоки карты заполнятся позже при старте игры, но VBO мы настроим сразу
        glBindBuffer(GL_ARRAY_BUFFER, instancePosVBO);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribDivisor(1, 1);

        glBindBuffer(GL_ARRAY_BUFFER, instanceColorVBO);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
        glEnableVertexAttribArray(2);
        glVertexAttribDivisor(2, 1);
        glBindVertexArray(0);

        // === ИНИЦИАЛИЗАЦИЯ VAO ДЛЯ ВРАГОВ И СНАРЯДОВ ===
        unsigned int projVAO, projVBO;
        glGenVertexArrays(1, &projVAO);
        glGenBuffers(1, &projVBO);
        glBindVertexArray(projVAO);
        glBindBuffer(GL_ARRAY_BUFFER, projVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);

        // === ИНИЦИАЛИЗАЦИЯ ПРИЦЕЛА ===
        float crosshairVertices[] = {
            -0.005f, -0.05f, 0.0f,  0.005f, -0.05f, 0.0f,  0.005f,  0.05f, 0.0f,
             0.005f,  0.05f, 0.0f, -0.005f,  0.05f, 0.0f, -0.005f, -0.05f, 0.0f,
            -0.05f, -0.005f, 0.0f,  0.05f, -0.005f, 0.0f,  0.05f,  0.005f, 0.0f,
             0.05f,  0.005f, 0.0f, -0.05f,  0.005f, 0.0f, -0.05f, -0.005f, 0.0f
        };
        unsigned int crosshairVAO, crosshairVBO;
        glGenVertexArrays(1, &crosshairVAO);
        glGenBuffers(1, &crosshairVBO);
        glBindVertexArray(crosshairVAO);
        glBindBuffer(GL_ARRAY_BUFFER, crosshairVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(crosshairVertices), crosshairVertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);

        // === ИНИЦИАЛИЗАЦИЯ КНОПОК МЕНЮ ===
        float playButtonVerts[] = {
            -0.2f,  0.15f, 0.0f,   0.2f,  0.15f, 0.0f,   0.2f,  0.35f, 0.0f,
             0.2f,  0.35f, 0.0f,  -0.2f,  0.35f, 0.0f,  -0.2f,  0.15f, 0.0f
        };
        float quitButtonVerts[] = {
            -0.2f, -0.35f, 0.0f,   0.2f, -0.35f, 0.0f,   0.2f, -0.15f, 0.0f,
             0.2f, -0.15f, 0.0f,  -0.2f, -0.15f, 0.0f,  -0.2f, -0.35f, 0.0f
        };

        unsigned int playVAO, playVBO, quitVAO, quitVBO;
        glGenVertexArrays(1, &playVAO); glGenBuffers(1, &playVBO);
        glBindVertexArray(playVAO);
        glBindBuffer(GL_ARRAY_BUFFER, playVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(playButtonVerts), playButtonVerts, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glGenVertexArrays(1, &quitVAO); glGenBuffers(1, &quitVBO);
        glBindVertexArray(quitVAO);
        glBindBuffer(GL_ARRAY_BUFFER, quitVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quitButtonVerts), quitButtonVerts, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);

        // === ИГРОВЫЕ ОБЪЕКТЫ ===
        Engine::Player player(glm::vec3(0.0f, 2.0f, 0.0f)); 
        Engine::Camera camera; 
        std::vector<Engine::Projectile> playerProjectiles;
        std::vector<Engine::Projectile> enemyProjectiles;
        std::vector<Engine::Bot> bots;

        GameState currentState = GameState::MainMenu;
        window.setCursorMode(true);

        auto lastTime = std::chrono::high_resolution_clock::now();
        bool mousePressedLastFrame = false;
        
        float spawnTimer = 0.0f;
        int score = 0;

        while (!window.shouldClose()) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
            lastTime = currentTime;

            window.pollEvents();
            
            bool mousePressed = window.isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);
            bool mouseClicked = mousePressed && !mousePressedLastFrame;
            mousePressedLastFrame = mousePressed;

            // ==========================================
            // ЛОГИКА СОСТОЯНИЙ
            // ==========================================
            if (currentState == GameState::MainMenu) {
                if (window.isKeyPressed(GLFW_KEY_ESCAPE)) break;

                double mx, my; window.getCursorPosition(mx, my);
                float ndcX = (float)(2.0 * mx) / window.getWidth() - 1.0f;
                float ndcY = 1.0f - (float)(2.0 * my) / window.getHeight();

                // Клик по "Играть"
                if (mouseClicked && ndcX > -0.2f && ndcX < 0.2f && ndcY > 0.15f && ndcY < 0.35f) {
                    currentState = GameState::Playing;
                    window.setCursorMode(false);
                    
                    // Сброс/старт новой игры
                    map.generateProceduralMap(); 
                    player.setPosition(glm::vec3(0.0f, 2.0f, 0.0f));
                    bots.clear();
                    playerProjectiles.clear();
                    enemyProjectiles.clear();
                    score = 0;
                    spawnTimer = 0.0f;

                    // Обновляем данные карты в видеокарте
                    const auto& blocks = map.getBlocks();
                    std::vector<glm::vec3> positions;
                    std::vector<glm::vec3> colors;
                    for (const auto& b : blocks) {
                        positions.push_back(b.position);
                        colors.push_back(b.color);
                    }
                    glBindBuffer(GL_ARRAY_BUFFER, instancePosVBO);
                    glBufferData(GL_ARRAY_BUFFER, positions.size() * sizeof(glm::vec3), positions.data(), GL_STATIC_DRAW);
                    glBindBuffer(GL_ARRAY_BUFFER, instanceColorVBO);
                    glBufferData(GL_ARRAY_BUFFER, colors.size() * sizeof(glm::vec3), colors.data(), GL_STATIC_DRAW);
                }
                // Клик по "Выход"
                else if (mouseClicked && ndcX > -0.2f && ndcX < 0.2f && ndcY > -0.35f && ndcY < -0.15f) {
                    break;
                }
            } 
            else if (currentState == GameState::Playing) {
                if (window.isKeyPressed(GLFW_KEY_ESCAPE)) {
                    currentState = GameState::MainMenu;
                    window.setCursorMode(true);
                }

                // Спавн ботов
                spawnTimer -= deltaTime;
                if (spawnTimer <= 0.0f) {
                    spawnTimer = 3.0f;
                    float rx = (std::rand() % 40) - 20.0f;
                    float rz = (std::rand() % 40) - 20.0f;
                    bots.emplace_back(glm::vec3(rx, 0.0f, rz));
                }

                // Ввод игрока
                camera.processMouse(window.consumeDeltaX(), window.consumeDeltaY());
                glm::vec3 wishDir(0.0f);
                glm::vec3 frontFlat = camera.getFront(); frontFlat.y = 0.0f;
                if (glm::length(frontFlat) > 0.001f) frontFlat = glm::normalize(frontFlat);
                glm::vec3 right = glm::normalize(glm::cross(camera.getFront(), glm::vec3(0.0f, 1.0f, 0.0f)));

                if (window.isKeyPressed(GLFW_KEY_W)) wishDir += frontFlat;
                if (window.isKeyPressed(GLFW_KEY_S)) wishDir -= frontFlat;
                if (window.isKeyPressed(GLFW_KEY_D)) wishDir += right;
                if (window.isKeyPressed(GLFW_KEY_A)) wishDir -= right;

                bool jumpPressed = window.isKeyPressed(GLFW_KEY_SPACE);
                bool dashPressed = window.isKeyPressed(GLFW_KEY_LEFT_SHIFT);
                bool slidePressed = window.isKeyPressed(GLFW_KEY_LEFT_CONTROL);

                player.update(deltaTime, map, wishDir, jumpPressed, dashPressed, slidePressed);
                camera.setPosition(player.getPosition() + glm::vec3(0.0f, player.getEyeHeight(), 0.0f));

                if (mouseClicked) {
                    glm::vec3 spawnPos = camera.getPosition() + camera.getFront() * 0.5f;
                    playerProjectiles.emplace_back(spawnPos, camera.getFront(), 40.0f);
                }

                // Боты
                for (auto& bot : bots) {
                    bot.update(deltaTime, player.getPosition(), map, enemyProjectiles);
                }

                // Пули игрока
                for (auto it = playerProjectiles.begin(); it != playerProjectiles.end(); ) {
                    it->update(deltaTime);
                    bool destroy = false;
                    if (map.hasBlock(glm::round(it->getPosition()))) destroy = true;

                    for (auto& bot : bots) {
                        if (bot.isAlive() && it->intersectsSphere(bot.getPosition(), bot.getRadius())) {
                            bot.takeDamage(15.0f);
                            destroy = true;
                            if (!bot.isAlive()) score += 100;
                        }
                    }
                    if (destroy || !it->isAlive()) it = playerProjectiles.erase(it);
                    else ++it;
                }

                // Очистка мертвых ботов
                bots.erase(std::remove_if(bots.begin(), bots.end(), [](const Engine::Bot& b) { return !b.isAlive(); }), bots.end());

                // Пули врагов
                for (auto it = enemyProjectiles.begin(); it != enemyProjectiles.end(); ) {
                    it->update(deltaTime);
                    bool destroy = false;
                    if (map.hasBlock(glm::round(it->getPosition()))) destroy = true;

                    if (it->intersectsSphere(camera.getPosition(), 0.6f)) {
                        destroy = true;
                        player.setPosition(glm::vec3(0.0f, 2.0f, 0.0f)); // Респавн при получении урона
                    }
                    if (destroy || !it->isAlive()) it = enemyProjectiles.erase(it);
                    else ++it;
                }
            }

            // ==========================================
            // РЕНДЕР
            // ==========================================
            glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            if (currentState == GameState::MainMenu) {
                glDisable(GL_DEPTH_TEST);
                uiShader.use();
                glUniform4f(glGetUniformLocation(uiShader.getID(), "uiColor"), 0.2f, 0.8f, 0.2f, 1.0f);
                glBindVertexArray(playVAO);
                glDrawArrays(GL_TRIANGLES, 0, 6);

                glUniform4f(glGetUniformLocation(uiShader.getID(), "uiColor"), 0.8f, 0.2f, 0.2f, 1.0f);
                glBindVertexArray(quitVAO);
                glDrawArrays(GL_TRIANGLES, 0, 6);
            } 
            else if (currentState == GameState::Playing) {
                // Карта
                shader.use();
                shader.setMat4("view", camera.getViewMatrix());
                float aspect = static_cast<float>(window.getWidth()) / static_cast<float>(window.getHeight());
                shader.setMat4("projection", camera.getProjection(aspect));
                shader.setMat4("model", glm::mat4(1.0f));
                
                glBindVertexArray(mapVAO);
                glDrawArraysInstanced(GL_TRIANGLES, 0, 36, static_cast<GLsizei>(map.getBlocks().size()));

                // Объекты
                objectShader.use();
                objectShader.setMat4("view", camera.getViewMatrix());
                objectShader.setMat4("projection", camera.getProjection(aspect));

                // Боты
                glUniform3f(glGetUniformLocation(objectShader.getID(), "objectColor"), 1.0f, 0.0f, 0.0f);
                glBindVertexArray(projVAO);
                for (const auto& bot : bots) {
                    glm::mat4 model = glm::translate(glm::mat4(1.0f), bot.getPosition());
                    model = glm::scale(model, glm::vec3(0.8f));
                    objectShader.setMat4("model", model);
                    glDrawArrays(GL_TRIANGLES, 0, 36);
                }

                // Пули игрока
                glUniform3f(glGetUniformLocation(objectShader.getID(), "objectColor"), 1.0f, 0.5f, 0.0f);
                for (const auto& p : playerProjectiles) {
                    glm::mat4 model = glm::translate(glm::mat4(1.0f), p.getPosition());
                    model = glm::scale(model, glm::vec3(0.2f));
                    objectShader.setMat4("model", model);
                    glDrawArrays(GL_TRIANGLES, 0, 36);
                }

                // Пули врагов
                glUniform3f(glGetUniformLocation(objectShader.getID(), "objectColor"), 0.0f, 0.8f, 1.0f);
                for (const auto& p : enemyProjectiles) {
                    glm::mat4 model = glm::translate(glm::mat4(1.0f), p.getPosition());
                    model = glm::scale(model, glm::vec3(0.3f));
                    objectShader.setMat4("model", model);
                    glDrawArrays(GL_TRIANGLES, 0, 36);
                }

                // Прицел
                glDisable(GL_DEPTH_TEST);
                uiShader.use();
                glUniform4f(glGetUniformLocation(uiShader.getID(), "uiColor"), 1.0f, 1.0f, 1.0f, 1.0f);
                glBindVertexArray(crosshairVAO);
                glDrawArrays(GL_TRIANGLES, 0, 12);
                glEnable(GL_DEPTH_TEST);
                glBindVertexArray(0);
            }

            window.swapBuffers();
        }
        
        // Очистка памяти
        glDeleteVertexArrays(1, &mapVAO);
        glDeleteVertexArrays(1, &projVAO);
        glDeleteVertexArrays(1, &crosshairVAO);
        glDeleteVertexArrays(1, &playVAO);
        glDeleteVertexArrays(1, &quitVAO);
        glDeleteBuffers(1, &mapVBO);
        glDeleteBuffers(1, &instancePosVBO);
        glDeleteBuffers(1, &instanceColorVBO);
        glDeleteBuffers(1, &projVBO);
        glDeleteBuffers(1, &crosshairVBO);
        glDeleteBuffers(1, &playVBO);
        glDeleteBuffers(1, &quitVBO);

    } 
    catch (const std::exception& e) {
        std::cerr << "Critical error: " << e.what() << std::endl;
        return -1;
    }
    return 0;
}