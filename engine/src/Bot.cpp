#include "Bot.hpp"
#include <cmath>

namespace Engine {

    Bot::Bot(glm::vec3 startPos) : m_position(startPos) {
        m_position.y = -0.5f; // Ставим на пол
    }

    void Bot::update(float deltaTime, const glm::vec3& playerPos, const Map& map, std::vector<Projectile>& outProjectiles) {
        if (m_shootCooldown > 0.0f) m_shootCooldown -= deltaTime;

        glm::vec3 toPlayer = playerPos - m_position;
        toPlayer.y = 0.0f;
        float dist = glm::length(toPlayer);

        if (dist > 0.1f) {
            glm::vec3 dir = glm::normalize(toPlayer);
            glm::vec3 moveDir(0.0f);

            // Держим среднюю дистанцию
            if (dist > 12.0f) {
                moveDir = dir; // Бежим к игроку
            } else if (dist < 6.0f) {
                moveDir = -dir; // Отбегаем от игрока
            } else {
                // Стренйфим (движемся вбок)
                moveDir = glm::vec3(dir.z, 0.0f, -dir.x); 
            }

            m_position += moveDir * m_speed * deltaTime;

            // Стрельба раз в 2 секунды
            if (dist < 20.0f && m_shootCooldown <= 0.0f) {
                m_shootCooldown = 2.0f;
                glm::vec3 shootTarget = playerPos;
                shootTarget.y -= 0.8f; // Целимся чуть ниже головы
                
                glm::vec3 shootDir = glm::normalize(shootTarget - m_position);
                // Снаряд врага летит со скоростью 15 (медленнее игрока, чтобы можно было уклониться)
                outProjectiles.emplace_back(m_position + shootDir * 0.5f, shootDir, 15.0f);
            }
        }
    }

} // namespace Engine