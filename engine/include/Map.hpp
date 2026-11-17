#pragma once

#include <vector>
#include <glm/glm.hpp>

namespace Engine {

class Map {
public:
    Map();

    void addBlock(const glm::vec3& position);
    void removeBlock(const glm::vec3& position);
    bool hasBlock(const glm::vec3& position) const;
    const std::vector<glm::vec3>& getBlocks() const { return m_blocks; }
    
    // НОВОЕ: Проверка, пересекается ли коробка (игрок) с блоками на карте
    bool checkCollision(const glm::vec3& boxMin, const glm::vec3& boxMax) const;

    void generateTestMap();

private:
    std::vector<glm::vec3> m_blocks;
};

} // namespace Engine