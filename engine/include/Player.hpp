#pragma once

#include <glm/glm.hpp>
#include "Map.hpp"

namespace Engine {

    class Player {
    public:
        Player(glm::vec3 startPos = glm::vec3(0.0f, 1.0f, 5.0f));

        // Обновленный update с Dash и Slide
        void update(float deltaTime, const Map& map, const glm::vec3& wishDir, bool jumpPressed, bool dashPressed, bool slidePressed);
        
        void setPosition(const glm::vec3& pos) { m_position = pos; }
        glm::vec3 getPosition() const { return m_position; }
        bool isGrounded() const { return m_isGrounded; }
        
        // Высота глаз для камеры (опускается при подкате)
        float getEyeHeight() const { return m_eyeHeight; }

    private:
        glm::vec3 m_position;
        glm::vec3 m_velocity;

        const float m_width = 0.6f;
        const float m_height = 1.8f;

        float m_gravity = 25.0f;
        float m_jumpForce = 8.0f;
        float m_speed = 6.0f;

        bool m_isGrounded = false;
        float m_eyeHeight = 1.6f;

        // Переменные для рывка
        float m_dashCooldown = 0.0f;
        float m_dashTimer = 0.0f;
        glm::vec3 m_dashDir;

        // Переменные для подката
        float m_slideTimer = 0.0f;
        bool m_isSliding = false;
    };

} // namespace Engine