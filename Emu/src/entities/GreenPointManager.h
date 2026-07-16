#pragma once

#include <SFML/Graphics.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

// 管理消弹生成的绿点：有自机时高速吸收，无自机时向版底掉落。
class GreenPointManager
{
public:
    GreenPointManager();

    void spawn(const std::vector<sf::Vector2f>& positions);
    std::uint32_t update(float dt, bool playerPresent, sf::Vector2f playerPosition);
    void render(sf::RenderWindow& window) const;
    void clear();

    std::size_t itemCount() const;

private:
    struct Item
    {
        sf::Vector2f position;
    };

    void loadTexture();

    sf::Texture texture;
    bool hasTexture;
    std::vector<Item> items;
};
