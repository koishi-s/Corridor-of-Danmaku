#pragma once

#include <SFML/Graphics.hpp>

#include <cstdint>
#include <vector>

// 管理 etbreak.png 的击破特效：敌人死亡和自机 MISS 都通过这里生成同一套爆散动画。
class BreakEffectManager
{
public:
    BreakEffectManager();

    void spawn(sf::Vector2f center,
               float scale = 1.0f,
               sf::Color tint = sf::Color::White,
               float durationScale = 1.0f);
    void update(float dt);
    void render(sf::RenderWindow& window) const;
    void clear();

private:
    struct Particle
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float age;
        float duration;
        float scale;
        float rotation;
        float rotationSpeed;
        sf::Color tint;
    };

    void loadTexture();

    sf::Texture texture;
    bool hasTexture;
    std::vector<Particle> particles;
};
