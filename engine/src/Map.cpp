#include "Map.hpp"
#include <algorithm>
#include <cmath>

namespace Engine {

Map::Map() {
    m_blocks.reserve(10000);
}

void Map::addBlock(const glm::vec3& position) {
    if (!hasBlock(position)) m_blocks.push_back(position);
}

void Map::removeBlock(const glm::vec3& position) {
    auto it = std::find(m_blocks.begin(), m_blocks.end(), position);
    if (it != m_blocks.end()) m_blocks.erase(it);
}

bool Map::hasBlock(const glm::vec3& position) const {
    return std::find(m_blocks.begin(), m_blocks.end(), position) != m_blocks.end();
}

// ИСПРАВЛЕННАЯ ПРОВЕРКА КОЛЛИЗИИ
bool Map::checkCollision(const glm::vec3& boxMin, const glm::vec3& boxMax) const {
    int minX = std::floor(boxMin.x);
    int maxX = std::floor(boxMax.x);
    int minY = std::floor(boxMin.y);
    int maxY = std::floor(boxMax.y);
    int minZ = std::floor(boxMin.z);
    int maxZ = std::floor(boxMax.z);

    for (int x = minX; x <= maxX; ++x) {
        for (int y = minY; y <= maxY; ++y) {
            for (int z = minZ; z <= maxZ; ++z) {
                if (hasBlock(glm::vec3((float)x, (float)y, (float)z))) {
                    // Границы блока в мировых координатах (от -0.5 до +0.5)
                    float blockMinX = x - 0.5f;
                    float blockMaxX = x + 0.5f;
                    float blockMinY = y - 0.5f;
                    float blockMaxY = y + 0.5f;
                    float blockMinZ = z - 0.5f;
                    float blockMaxZ = z + 0.5f;

                    // Строгое пересечение (если мы просто касаемся грани, это не коллизия)
                    if (boxMin.x < blockMaxX && boxMax.x > blockMinX &&
                        boxMin.y < blockMaxY && boxMax.y > blockMinY &&
                        boxMin.z < blockMaxZ && boxMax.z > blockMinZ) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

void Map::generateTestMap() {
    for (int x = -5; x < 5; ++x) {
        for (int z = -5; z < 5; ++z) {
            addBlock(glm::vec3((float)x, -1.0f, (float)z));
        }
    }
    for (int y = 0; y < 4; ++y) {
        for (int x = -5; x < 5; ++x) {
            addBlock(glm::vec3((float)x, (float)y, -5.0f));
        }
    }
    // Ступеньки для прыжков
    addBlock(glm::vec3(2.0f, 0.0f, 0.0f));
    addBlock(glm::vec3(2.0f, 1.0f, 0.0f));
}

} // namespace Engine