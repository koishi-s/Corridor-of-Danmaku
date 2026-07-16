#pragma once

#include "Bullet.h"

#include <SFML/Graphics.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

// Configuration for an enemy bullet emitter.
struct BulletEmitterConfig
{
    BulletType type = BulletType::SmallOrb;
    std::size_t colorIndex = 0;
    std::size_t bulletCount = 1;
    float directionDegrees = 180.0f;
    float directionStepPerFireDegrees = 0.0f;
    bool oscillateDirectionStep = false;
    float angleStepDegrees = 0.0f;
    float bulletSpeed = 200.0f;
    float bulletSpeedStep = 0.0f;
    sf::Vector2f bulletVelocityScale = { 1.0f, 1.0f };
    bool rotateVelocityScaleWithDirection = false;
    float bulletDeceleration = 0.0f;
    float bulletSpeedFloor = 0.0f;
    sf::Vector2f bulletAcceleration = { 0.0f, 0.0f };
    int bulletBounceCount = 0;
    float fireInterval = 1.0f;
    std::size_t maxFireCount = 0;
    float visualScale = 2.0f;
    bool aimAtTarget = false;
    bool alignBulletToVelocity = true;
    bool randomizeColor = false;
    std::size_t randomColorCount = 0;
    bool alternateColor = false;
    std::size_t alternateColorIndex = 0;
    bool randomizeDirection = false;
    float randomDirectionSpreadDegrees = 360.0f;
    float randomBulletJitterDegrees = 0.0f;
    sf::Vector2f sourceOffset = { 0.0f, 0.0f };
    sf::Vector2f bulletSourceStep = { 0.0f, 0.0f };
};

// Bullet emitter bound to a movable position provider.
class BulletEmitter
{
public:
    using PositionProvider = std::function<sf::Vector2f()>;

    BulletEmitter();
    explicit BulletEmitter(const BulletEmitterConfig& config);

    void bindTo(PositionProvider provider);
    void setConfig(const BulletEmitterConfig& config);
    void setDirectionDegrees(float degrees);
    void setAngleStepDegrees(float degrees);
    void setSourceOffset(sf::Vector2f offset);
    const BulletEmitterConfig& config() const;

    void setEnabled(bool enabled);
    bool isEnabled() const;
    bool isBound() const;

    void update(float dt, sf::Vector2f targetPosition);
    void render(sf::RenderWindow& window) const;
    void fireAt(sf::Vector2f targetPosition);
    void clearBullets();
    std::vector<sf::Vector2f> destroyBulletsInPlayArea();
    std::vector<sf::Vector2f> destroyBulletsInPlayAreaIf(
        const std::function<bool(sf::Vector2f, float)>& predicate);
    bool collidesWithCircle(sf::Vector2f center, float radius) const;
    std::uint32_t updateGraze(sf::Vector2f center, float radius, float grazeMargin);

    std::size_t activeBulletCount() const;
    const std::vector<Bullet>& bullets() const;

private:
    sf::Vector2f sourcePosition() const;
    float firingDirection(sf::Vector2f source, sf::Vector2f target) const;
    static sf::Vector2f velocityFromAngle(float degrees, float speed);

    PositionProvider positionProvider;
    BulletEmitterConfig emitterConfig;
    std::vector<Bullet> activeBullets;
    float fireTimer;
    std::size_t firedCount;
    bool enabled;
};
