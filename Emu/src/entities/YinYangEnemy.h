#pragma once

#include <SFML/Graphics.hpp>

#include <cstddef>

// Yin-yang orb enemy: body plus a rotating ring effect.
class YinYangEnemy
{
public:
    YinYangEnemy(std::size_t colorIndex, float pathY, float startDelay);
    YinYangEnemy(std::size_t colorIndex,
                 sf::Vector2f hoverPosition,
                 float startDelay,
                 float lifeDuration);
    YinYangEnemy(std::size_t colorIndex,
                 sf::Vector2f hoverPosition,
                 float startDelay,
                 float lifeDuration,
                 bool leaveDownward);

    void update(float dt);
    void render(sf::RenderWindow& window) const;
    bool takeDamage(float damage);
    void setInvincibleDuration(float duration);

    bool isActive() const;
    bool isAttackable() const;
    sf::Vector2f position() const;
    float hitRadius() const;

private:
    enum class MotionMode
    {
        Crossing,
        Hovering
    };

    void loadTexture();
    void updateSpriteTransforms();
    void updateTextureRects();

    sf::Texture texture;
    sf::Sprite bodySprite;
    sf::Sprite ringSprite;
    bool hasTexture;
    bool active;
    MotionMode motionMode;
    std::size_t colorIndex;
    sf::Vector2f centerPosition;
    sf::Vector2f hoverPosition;
    float pathY;
    float startDelay;
    float lifeDuration;
    float elapsedTime;
    float ringAngle;
    float hitFlashTime;
    float health;
    float invincibleDuration;
    bool leaveDownward;
};
