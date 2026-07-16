#pragma once

#include <SFML/Graphics.hpp>

#include <cstddef>

// 鬼火敌人：四种颜色共用一套横向飞行动画，血量较薄，适合作为轻型杂兵。
class WispEnemy
{
public:
    WispEnemy(std::size_t colorIndex, float pathY, float startDelay);
    WispEnemy(std::size_t colorIndex,
              sf::Vector2f appearPosition,
              float startDelay,
              float lifeDuration);

    void update(float dt);
    void render(sf::RenderWindow& window) const;
    bool takeDamage(float damage);

    bool isActive() const;
    bool isAttackable() const;
    sf::Vector2f position() const;
    float hitRadius() const;

private:
    enum class MotionMode
    {
        Crossing,
        Appearing
    };

    void loadTexture();
    void updateTextureRect();

    sf::Texture texture;
    sf::Sprite sprite;
    bool hasTexture;
    bool active;
    MotionMode motionMode;
    std::size_t colorIndex;
    sf::Vector2f appearPosition;
    float pathY;
    float startDelay;
    float lifeDuration;
    float elapsedTime;
    float animationTime;
    float hitFlashTime;
    float health;
    int animationFrame;
};
