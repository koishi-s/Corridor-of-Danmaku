#pragma once

#include "Player.h"
#include "../util/Random.h"

#include <SFML/Graphics.hpp>

#include <array>
#include <cstddef>
#include <vector>

// 管理自机主炮、四个子机、激光、低速弹及对应命中特效。
class PlayerWeapon
{
public:
    PlayerWeapon();

    void update(float dt, const Player& player, bool shootingDisabled = false);
    void render(sf::RenderWindow& window) const;
    void renderForeground(sf::RenderWindow& window) const;
    void setLaserTarget(sf::Vector2f position, float radius);
    void setForceOptionsHidden(bool hidden);
    bool isLaserHittingTarget() const;

    // 这些接口供后续敌人碰撞系统查询并登记弹丸命中。
    std::size_t projectileCount() const;
    sf::Vector2f projectilePosition(std::size_t index) const;
    float projectileRadius(std::size_t index) const;
    float projectileDamage(std::size_t index) const;
    void registerProjectileHit(std::size_t index);

private:
    enum class ProjectileKind
    {
        MainCannon,
        OptionShot
    };

    enum class ImpactKind
    {
        MainCannon,
        OptionShot
    };

    struct Projectile
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        ProjectileKind kind;
        float radius;
        bool active;
    };

    struct ImpactEffect
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        ImpactKind kind;
        int frame;
        float frameTime;
    };

    struct LaserImpactParticle
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float age;
        float lifetime;
    };

    void loadTextures();
    void updateOptions(float dt, const Player& player);
    void updateShooting(float dt, const Player& player);
    void updateProjectiles(float dt);
    void updateImpactEffects(float dt);
    void updateLaserImpactParticles(float dt);
    void updateLaserCollisions();
    void fireMainCannon(sf::Vector2f playerPosition);
    void fireOptionPair(bool sidePair);
    void spawnImpact(sf::Vector2f position, ImpactKind kind);

    void renderLasers(sf::RenderWindow& window) const;
    void renderOptions(sf::RenderWindow& window) const;
    void renderOptionGlows(sf::RenderWindow& window) const;
    void renderLaserImpacts(sf::RenderWindow& window) const;
    void renderProjectiles(sf::RenderWindow& window) const;
    void renderImpactEffects(sf::RenderWindow& window) const;

    sf::Texture playerTexture;
    sf::Texture glowTexture;
    Random effectRandom;
    bool hasPlayerTexture;
    bool hasGlowTexture;

    std::array<sf::Vector2f, 4> optionPositions;
    std::array<sf::Vector2f, 4> optionOffsets;
    bool optionsInitialized;
    bool lowSpeedMode;
    bool shooting;
    bool optionsVisible;
    bool forceOptionsHidden;
    bool fireSidePairNext;

    float mainShotTimer;
    float optionShotTimer;
    float innerPulseTime;
    float glowAnimationTime;
    float laserFlowTime;
    float laserExtension;

    bool hasLaserTarget;
    sf::Vector2f laserTargetPosition;
    float laserTargetRadius;
    std::array<float, 4> laserLengths;
    std::array<bool, 4> laserHitFlags;

    std::vector<Projectile> projectiles;
    std::vector<ImpactEffect> impactEffects;
    std::vector<LaserImpactParticle> laserImpactParticles;
};
