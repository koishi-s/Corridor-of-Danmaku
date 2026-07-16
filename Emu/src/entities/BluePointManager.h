#pragma once

#include <SFML/Graphics.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

// 管理蓝点得分道具：默认下落，玩家到达收取线后会全场自动吸收。
class BluePointManager
{
public:
    struct CollectionResult
    {
        std::uint32_t score = 0;
        std::uint32_t pointCount = 0;
    };

    BluePointManager();

    void spawn(const std::vector<sf::Vector2f>& positions);
    void spawnBurst(sf::Vector2f center, std::size_t count);
    CollectionResult update(float dt,
                            bool playerPresent,
                            sf::Vector2f playerPosition,
                            bool autoCollectActive,
                            bool doubleScoreActive);
    void render(sf::RenderWindow& window) const;
    void clear();
    void resetAutoCollect();

    std::size_t itemCount() const;

private:
    struct Item
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float age;
        bool autoCollect;
    };

    void loadTexture();

    sf::Texture texture;
    bool hasTexture;
    std::vector<Item> items;
};
