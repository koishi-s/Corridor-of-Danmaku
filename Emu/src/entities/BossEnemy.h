#pragma once

#include <SFML/Graphics.hpp>

#include <random>

// Boss enemy used by the stage boss section.
class BossEnemy
{
public:
    enum class MotionMode
    {
        NonSpellHorizontal,
        NonSpellWideHorizontal,
        Static,
        Orbit,
        PressRise,
        TriangleLoop,
        ReflectLaser
    };

    enum class HealthRingMode
    {
        NormalSegment,
        SpellSegment,
        FullRing
    };

    BossEnemy();

    void update(float dt);
    void render(sf::RenderWindow& window) const;
    bool takeDamage(float damage);
    void beginPhase(float maxHealth,
                    float invincibleDuration,
                    MotionMode motionMode,
                    HealthRingMode healthRingMode);
    void setPhasePositionOffset(sf::Vector2f offset);
    void triggerReflectLaserMove();
    bool consumeMoveTriggered();

    bool isPresent() const;
    bool isAttackable() const;
    bool isAlive() const;
    sf::Vector2f position() const;
    float hitRadius() const;
    float healthRatio() const;

private:
    void loadTextures();
    void chooseNextTarget();
    void updateFrame();
    void renderHealthRing(sf::RenderWindow& window) const;
    sf::Vector2f targetPositionForMotion() const;
    static float smoothStep(float value);

    sf::Texture bossTexture;
    sf::Texture magicSquareTexture;
    sf::Sprite bossSprite;
    sf::Sprite magicSquareSprite;
    bool hasBossTexture;
    bool hasMagicSquareTexture;
    sf::Vector2f basePosition;
    sf::Vector2f moveStartPosition;
    sf::Vector2f moveTargetPosition;
    float animationTime;
    float movementTime;
    float movementDuration;
    float retargetTimer;
    float magicRotation;
    float entranceTime;
    float phaseTime;
    float phaseMoveTime;
    sf::Vector2f phaseMoveStartPosition;
    sf::Vector2f phasePositionOffset;
    float health;
    float maxHealth;
    float invincibleTime;
    MotionMode motionMode;
    HealthRingMode healthRingMode;
    bool defeated;
    bool moveTriggered;
    int animationFrame;
    std::mt19937 randomEngine;
};
