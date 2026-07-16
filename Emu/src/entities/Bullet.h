#pragma once

#include <SFML/Graphics.hpp>

#include <cstddef>
#include <cstdint>

// 当前阶段支持的敌弹类型，名称与两张子弹素材中的指定行一一对应。
enum class BulletType
{
    Laser,
    Scale,
    Ring,
    SmallOrb,
    Rice,
    LightOrb,
    Dot,
    Star,
    MediumOrb,
    Knife,
    Oval,
    LargeOrb
};

// 单颗敌弹，负责素材裁切、移动、朝向、判定半径和出界回收。
class Bullet
{
public:
    Bullet(BulletType type,
           std::size_t colorIndex,
           sf::Vector2f position,
           sf::Vector2f velocity,
           float visualScale = 2.0f,
           bool alignToVelocity = true);

    void update(float dt);
    void render(sf::RenderWindow& window) const;

    BulletType bulletType() const;
    std::size_t colorIndex() const;
    sf::Vector2f position() const;
    sf::Vector2f velocity() const;
    float collisionRadius() const;
    bool isActive() const;

    bool collidesWithCircle(sf::Vector2f center, float circleRadius) const;
    bool updateGraze(sf::Vector2f center, float hitboxRadius, float grazeMargin);
    bool consumeReflectionSpawn(sf::Vector2f& position, sf::Vector2f& velocity, int& bounceCount);
    void setPosition(sf::Vector2f value);
    void setVelocity(sf::Vector2f value);
    void setAcceleration(sf::Vector2f value);
    void setSpeedFloor(float value);
    void setAngularVelocity(float degreesPerSecond);
    void setPlayAreaBounceCount(int count);
    void deactivate();

    // 返回该弹型在素材中可选择的颜色数量，颜色索引按从左到右排列。
    static std::size_t availableColorCount(BulletType type);

private:
    static void loadSharedTextures();
    static sf::Texture& textureFor(BulletType type);
    static bool textureAvailableFor(BulletType type);
    void alignSpriteToVelocity();
    bool laserCapsuleIntersectsCircle(sf::Vector2f center, float circleRadius) const;
    bool isOutsidePlayArea() const;

    static sf::Texture bullet1Texture;
    static sf::Texture bullet2Texture;
    static sf::Texture bullet4Texture;
    static sf::Texture laser1Texture;
    static sf::Texture reflectionEffectTexture;
    static bool bullet1TextureAvailable;
    static bool bullet2TextureAvailable;
    static bool bullet4TextureAvailable;
    static bool laser1TextureAvailable;
    static bool reflectionEffectTextureAvailable;
    static bool textureLoadAttempted;

    BulletType type;
    std::size_t paletteIndex;
    sf::Sprite sprite;
    sf::Vector2f currentPosition;
    sf::Vector2f currentVelocity;
    sf::Vector2f acceleration;
    sf::Vector2f reflectionPosition;
    sf::Vector2f reflectionVelocity;
    sf::Vector2f pendingReflectionPosition;
    sf::Vector2f pendingReflectionVelocity;
    float radius;
    float angularVelocity;
    float speedFloor;
    float reflectionTimer;
    int pendingReflectionBounceCount;
    int remainingPlayAreaBounces;
    std::uint8_t grazeCount;
    bool alignWithVelocity;
    bool active;
    bool hasTexture;
    bool hasPendingReflectionSpawn;
};
