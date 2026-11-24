#pragma once

#include <vector>
#include <glm/glm.hpp>
#include <cstdlib> // Для std::rand и std::srand
#include <ctime>   // Для std::time

namespace Engine {

    // Структура для хранения блока (позиция + цвет)
    struct Block {
        glm::vec3 position;
        glm::vec3 color;
    };

    class Map {
    public:
        Map();

        // Добавить блок с цветом
        void addBlock(const glm::vec3& position, const glm::vec3& color);

        void removeBlock(const glm::vec3& position);
        bool hasBlock(const glm::vec3& position) const;

        // Возвращает вектор структур Block
        const std::vector<Block>& getBlocks() const { return m_blocks; }

        bool checkCollision(const glm::vec3& boxMin, const glm::vec3& boxMax) const;

        // Генерация арены (от одногрупника)
        void generateArenaMap();

        void generateProceduralMap();

    private:
        std::vector<Block> m_blocks;
    };

} // namespace Engine