#include "Window.hpp"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Map.hpp"
#include "Projectile.hpp"
#include "Player.hpp"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <chrono>
#include <vector>
#include <cmath>

const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aInstancePos;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    vec3 worldPos = aPos + aInstancePos;
    gl_Position = projection * view * model * vec4(worldPos, 1.0);
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
uniform vec3 objectColor;
out vec4 FragColor;
void main() {
    FragColor = vec4(objectColor, 1.0);
}
)";

int main() {
    try {
        Engine::Window window(1280, 720, "3D Shooter | Smooth Movement");
        glEnable(GL_DEPTH_TEST);
        Engine::Shader shader(vertexShaderSource, fragmentShaderSource);

        Engine::Map map;
        map.generateTestMap();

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

        unsigned int mapVAO, mapVBO, instanceVBO;
        glGenVertexArrays(1, &mapVAO);
        glGenBuffers(1, &mapVBO);
        glGenBuffers(1, &instanceVBO);
        glBindVertexArray(mapVAO);
        glBindBuffer(GL_ARRAY_BUFFER, mapVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        const auto& blocks = map.getBlocks();
        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
        glBufferData(GL_ARRAY_BUFFER, blocks.size() * sizeof(glm::vec3), blocks.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribDivisor(1, 1);

        unsigned int projVAO, projVBO;
        glGenVertexArrays(1, &projVAO);
        glGenBuffers(1, &projVBO);
        glBindVertexArray(projVAO);
        glBindBuffer(GL_ARRAY_BUFFER, projVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        Engine::Player player(glm::vec3(0.0f, 2.0f, 5.0f));
        Engine::Camera camera; 

        std::vector<Engine::Projectile> projectiles;
        std::vector<glm::vec3> enemies = {
            glm::vec3(0.0f, 0.5f, -3.0f),
            glm::vec3(2.0f, 0.5f, -2.0f)
        };

        auto lastTime = std::chrono::high_resolution_clock::now();
        bool mousePressedLastFrame = false;

        while (!window.shouldClose()) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
            lastTime = currentTime;

            window.pollEvents();
            if (window.isKeyPressed(GLFW_KEY_ESCAPE)) break;

            camera.processMouse(window.consumeDeltaX(), window.consumeDeltaY());

            // === ИСПРАВЛЕННЫЙ ВВОД ДЛЯ WASD ===
            glm::vec3 wishDir(0.0f);
            
            // Направление взгляда по полу (игнорируем Y)
            glm::vec3 frontFlat = camera.getFront();
            frontFlat.y = 0.0f;
            if (glm::length(frontFlat) > 0.001f) frontFlat = glm::normalize(frontFlat);
            
            // Вектор "вправо" относительно камеры
            glm::vec3 right = glm::normalize(glm::cross(camera.getFront(), glm::vec3(0.0f, 1.0f, 0.0f)));

            if (window.isKeyPressed(GLFW_KEY_W)) wishDir += frontFlat;
            if (window.isKeyPressed(GLFW_KEY_S)) wishDir -= frontFlat;
            if (window.isKeyPressed(GLFW_KEY_D)) wishDir += right;
            if (window.isKeyPressed(GLFW_KEY_A)) wishDir -= right;
            
            bool jumpPressed = window.isKeyPressed(GLFW_KEY_SPACE);

            player.update(deltaTime, map, wishDir, jumpPressed);

            // Привязка камеры к голове (высота глаз 1.6)
            camera.setPosition(player.getPosition() + glm::vec3(0.0f, 1.6f, 0.0f));

            // Стрельба
            bool mousePressed = window.isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);
            if (mousePressed && !mousePressedLastFrame) {
                glm::vec3 spawnPos = camera.getPosition() + camera.getFront() * 0.5f;
                projectiles.emplace_back(spawnPos, camera.getFront(), 30.0f);
            }
            mousePressedLastFrame = mousePressed;

            // Обновление снарядов
            for (auto it = projectiles.begin(); it != projectiles.end(); ) {
                it->update(deltaTime);
                bool destroyProjectile = false;

                glm::vec3 roundedPos = glm::round(it->getPosition());
                if (map.hasBlock(roundedPos)) destroyProjectile = true;

                for (auto enemyIt = enemies.begin(); enemyIt != enemies.end(); ) {
                    if (it->intersectsSphere(*enemyIt, 0.8f)) {
                        destroyProjectile = true;
                        enemyIt = enemies.erase(enemyIt);
                    } else {
                        ++enemyIt;
                    }
                }

                if (destroyProjectile || !it->isAlive()) {
                    it = projectiles.erase(it);
                } else {
                    ++it;
                }
            }

            // Рендер
            glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            shader.use();
            shader.setMat4("view", camera.getViewMatrix());
            shader.setMat4("projection", camera.getProjection(1280.0f / 720.0f));

            shader.setMat4("model", glm::mat4(1.0f));
            glUniform3f(glGetUniformLocation(shader.getID(), "objectColor"), 0.6f, 0.6f, 0.6f);
            glBindVertexArray(mapVAO);
            glDrawArraysInstanced(GL_TRIANGLES, 0, 36, static_cast<GLsizei>(blocks.size()));

            glUniform3f(glGetUniformLocation(shader.getID(), "objectColor"), 1.0f, 0.0f, 0.0f);
            glBindVertexArray(projVAO);
            for (const auto& enemyPos : enemies) {
                glm::mat4 model = glm::translate(glm::mat4(1.0f), enemyPos);
                shader.setMat4("model", model);
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }

            glUniform3f(glGetUniformLocation(shader.getID(), "objectColor"), 1.0f, 0.5f, 0.0f);
            for (const auto& p : projectiles) {
                glm::mat4 model = glm::translate(glm::mat4(1.0f), p.getPosition());
                model = glm::scale(model, glm::vec3(0.2f));
                shader.setMat4("model", model);
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }

            window.swapBuffers();
        }

        glDeleteVertexArrays(1, &mapVAO);
        glDeleteVertexArrays(1, &projVAO);
        glDeleteBuffers(1, &mapVBO);
        glDeleteBuffers(1, &instanceVBO);
        glDeleteBuffers(1, &projVBO);
    } 
    catch (const std::exception& e) {
        std::cerr << "Critical error: " << e.what() << std::endl;
        return -1;
    }
    return 0;
}