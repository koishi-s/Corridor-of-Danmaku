#pragma once

#include <SFML/Graphics.hpp>

// Large fairy enemy: handles entering, waiting, firing, leaving, damage, and death.
class LargeFairyEnemy
{
public:
    LargeFairyEnemy();
    LargeFairyEnemy(sf::Vector2f waitPosition, float startDelay, float waitDuration);

    void update(float dt);
    void render(sf::RenderWindow& window) const;
    bool takeDamage(float damage);
    void setInvincibleDuration(float duration);

    bool isAlive() const;
    bool isActive() const;
    bool isAttackable() const;
    bool isFiring() const;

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
    float phaseTime;
    float animationTime;
    float hitFlashTime;
    float health;
    sf::Vector2f enterStartPoint;
    sf::Vector2f waitPoint;
    sf::Vector2f leavePoint;
    float startDelay;
    float waitDuration;
    float invincibleDuration;
    int animationFrame;
};
