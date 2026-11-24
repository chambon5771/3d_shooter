#pragma once

#include <glm/glm.hpp>
#include "Map.hpp"
#include "Projectile.hpp"
#include <vector>

namespace Engine {

    class Bot {
    public:
        Bot(glm::vec3 startPos);

        // Обновляет поведение бота (движение и стрельба)
        void update(float deltaTime, const glm::vec3& playerPos, const Map& map, std::vector<Projectile>& outProjectiles);

        glm::vec3 getPosition() const { return m_position; }
        bool isAlive() const { return m_health > 0.0f; }
        void takeDamage(float amount) { m_health -= amount; }
        
        float getRadius() const { return 0.4f; }

    private:
        glm::vec3 m_position;
        float m_health = 30.0f;
        float m_speed = 4.0f;
        float m_shootCooldown = 0.0f;
    };

} // namespace Engine