#pragma once

#include <SFML/Graphics.hpp>

#include <cstddef>

// Small fairy enemy used by mid-stage formations.
class SmallFairyEnemy
{
public:
    SmallFairyEnemy(std::size_t colorIndex, sf::Vector2f waitPosition);
    SmallFairyEnemy(std::size_t colorIndex,
                    sf::Vector2f waitPosition,
                    float waitDuration,
                    bool enterFromLeft);

    void update(float dt);
    void render(sf::RenderWindow& window) const;
    bool takeDamage(float damage);

    bool isActive() const;
    bool isAttackable() const;
    sf::Vector2f position() const;
    float hitRadius() const;

private:
    enum class Phase
    {
        Entering,
        Waiting,
        PreparingToLeave,
        Leaving,
        Dead
    };

    void loadTexture();
    void updateMovement(float dt);
    void updateAnimation(float dt);
    void updateTextureRect();

    sf::Texture texture;
    sf::Sprite sprite;
    bool hasTexture;
    Phase phase;
    std::size_t colorIndex;
    sf::Vector2f waitPoint;
    float waitDuration;
    bool enterFromLeft;
    float phaseTime;
    float animationTime;
    float hitFlashTime;
    float health;
    int animationFrame;
};
