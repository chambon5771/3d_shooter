#include "Player.hpp"
#include <cmath>

namespace Engine {

    Player::Player(glm::vec3 startPos) : m_position(startPos) {}

    void Player::update(float deltaTime, const Map& map, const glm::vec3& wishDir, bool jumpPressed, bool dashPressed, bool slidePressed) {
        // 1. Обновляем таймеры Dash и Slide
        if (m_dashCooldown > 0.0f) m_dashCooldown -= deltaTime;
        if (m_dashTimer > 0.0f) m_dashTimer -= deltaTime;
        if (m_slideTimer > 0.0f) m_slideTimer -= deltaTime;

        // 2. Гравитация
        m_velocity.y -= m_gravity * deltaTime;
        
        // Ограничение скорости падения (чтобы не проваливаться сквозь пол)
        if (m_velocity.y < -50.0f) m_velocity.y = -50.0f;

        // 3. Прыжок
        if (jumpPressed && m_isGrounded && !m_isSliding) {
            m_velocity.y = m_jumpForce;
            m_isGrounded = false;
        }

        // 4. Подкат (Slide)
        if (slidePressed && m_isGrounded && !m_isSliding && glm::length(wishDir) > 0.0f) {
            m_isSliding = true;
            m_slideTimer = 0.8f; // Длительность подката
            m_eyeHeight = 0.8f;  // Опускаем камеру
        }

        if (m_isSliding) {
            if (m_slideTimer <= 0.0f || !m_isGrounded) {
                m_isSliding = false;
                m_eyeHeight = 1.6f; // Возвращаем камеру
            }
        }

        // 5. Рывок (Dash)
        if (dashPressed && m_dashCooldown <= 0.0f && glm::length(wishDir) > 0.0f) {
            m_dashTimer = 0.15f;      // Длительность рывка
            m_dashCooldown = 1.0f;    // Кулдаун
            m_dashDir = glm::normalize(wishDir);
        }

        // 6. Движение
        if (m_dashTimer > 0.0f) {
            // Во время рывка летим с огромной скоростью
            m_velocity.x = m_dashDir.x * 30.0f;
            m_velocity.z = m_dashDir.z * 30.0f;
        } else {
            // Обычное движение (с инерцией)
            glm::vec3 moveDir = wishDir;
            moveDir.y = 0.0f;
            if (glm::length(moveDir) > 0.0f) moveDir = glm::normalize(moveDir);
            
            float currentSpeed = m_isSliding ? m_speed * 1.5f : m_speed;
            float accel = 15.0f;
            
            m_velocity.x += (moveDir.x * currentSpeed - m_velocity.x) * accel * deltaTime;
            m_velocity.z += (moveDir.z * currentSpeed - m_velocity.z) * accel * deltaTime;
        }

        // 7. Коллизии по осям (X, Z, Y)
        // Ось X
        m_position.x += m_velocity.x * deltaTime;
        glm::vec3 minBox = m_position - glm::vec3(m_width / 2.0f, 0.0f, m_width / 2.0f);
        glm::vec3 maxBox = m_position + glm::vec3(m_width / 2.0f, m_height, m_width / 2.0f);
        if (map.checkCollision(minBox, maxBox)) {
            m_position.x -= m_velocity.x * deltaTime;
            m_velocity.x = 0.0f;
        }

        // Ось Z
        m_position.z += m_velocity.z * deltaTime;
        minBox = m_position - glm::vec3(m_width / 2.0f, 0.0f, m_width / 2.0f);
        maxBox = m_position + glm::vec3(m_width / 2.0f, m_height, m_width / 2.0f);
        if (map.checkCollision(minBox, maxBox)) {
            m_position.z -= m_velocity.z * deltaTime;
            m_velocity.z = 0.0f;
        }

        // Ось Y
        m_position.y += m_velocity.y * deltaTime;
        minBox = m_position - glm::vec3(m_width / 2.0f, 0.0f, m_width / 2.0f);
        maxBox = m_position + glm::vec3(m_width / 2.0f, m_height, m_width / 2.0f);
        
        m_isGrounded = false;
        if (map.checkCollision(minBox, maxBox)) {
            m_position.y -= m_velocity.y * deltaTime;
            if (m_velocity.y < 0.0f) m_isGrounded = true;
            m_velocity.y = 0.0f;
        }
    }

} // namespace Engine