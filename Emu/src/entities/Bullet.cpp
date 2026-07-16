#include "Bullet.h"

#include "../core/Constants.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>

namespace
{
    constexpr float Pi = 3.14159265358979323846f;
    constexpr float RemovalMargin = 128.0f;
    constexpr float BulletCollisionScale = 0.78f;

    enum class BulletAtlas
    {
        Bullet1,
        Bullet2,
        Bullet4,
        Laser1
    };

    struct BulletFrame
    {
        BulletAtlas atlas;
        int top;
        int width;
        int height;
        int colorStride;
        std::size_t colorCount;
        float baseRadius;
    };

    BulletFrame frameFor(BulletType type)
    {
        switch (type)
        {
        case BulletType::Laser:
            return { BulletAtlas::Laser1, 0, 256, 16, 0, 16, 3.0f };
        case BulletType::Scale:
            return { BulletAtlas::Bullet1, 16, 16, 16, 16, 16, 3.5f };
        case BulletType::Ring:
            return { BulletAtlas::Bullet1, 32, 16, 16, 16, 16, 5.0f };
        case BulletType::SmallOrb:
            return { BulletAtlas::Bullet1, 48, 16, 16, 16, 16, 5.0f };
        case BulletType::Rice:
            return { BulletAtlas::Bullet1, 64, 16, 16, 16, 16, 2.5f };
        case BulletType::LightOrb:
            return { BulletAtlas::Bullet4, 0, 64, 64, 64, 8, 17.0f };
        case BulletType::Dot:
            return { BulletAtlas::Bullet1, 240, 8, 8, 8, 16, 2.0f };
        case BulletType::Star:
            return { BulletAtlas::Bullet2, 0, 32, 32, 32, 8, 8.0f };
        case BulletType::MediumOrb:
            return { BulletAtlas::Bullet2, 32, 32, 32, 32, 8, 10.0f };
        case BulletType::Knife:
            return { BulletAtlas::Bullet2, 96, 32, 32, 32, 8, 5.0f };
        case BulletType::Oval:
            return { BulletAtlas::Bullet2, 128, 32, 32, 32, 8, 7.0f };
        case BulletType::LargeOrb:
            return { BulletAtlas::Bullet2, 192, 64, 64, 64, 4, 24.0f };
        }

        return { BulletAtlas::Bullet1, 48, 16, 16, 16, 16, 5.0f };
    }

    template <std::size_t Size>
    bool loadFirstExisting(sf::Texture& texture,
                           const std::array<std::filesystem::path, Size>& candidates)
    {
        for (const auto& path : candidates)
        {
            if (texture.loadFromFile(path))
            {
                texture.setSmooth(false);
                return true;
            }
        }

        return false;
    }
}

sf::Texture Bullet::bullet1Texture;
sf::Texture Bullet::bullet2Texture;
sf::Texture Bullet::bullet4Texture;
sf::Texture Bullet::laser1Texture;
sf::Texture Bullet::reflectionEffectTexture;
bool Bullet::bullet1TextureAvailable = false;
bool Bullet::bullet2TextureAvailable = false;
bool Bullet::bullet4TextureAvailable = false;
bool Bullet::laser1TextureAvailable = false;
bool Bullet::reflectionEffectTextureAvailable = false;
bool Bullet::textureLoadAttempted = false;

Bullet::Bullet(BulletType type,
               std::size_t colorIndex,
               sf::Vector2f position,
               sf::Vector2f velocity,
               float visualScale,
               bool alignToVelocity)
    : type(type)
    , paletteIndex(0)
    , sprite(textureFor(type))
    , currentPosition(position)
    , currentVelocity(velocity)
    , acceleration(0.0f, 0.0f)
    , reflectionPosition(position)
    , reflectionVelocity(0.0f, 0.0f)
    , pendingReflectionPosition(position)
    , pendingReflectionVelocity(0.0f, 0.0f)
    , radius(0.0f)
    , angularVelocity(0.0f)
    , speedFloor(0.0f)
    , reflectionTimer(0.0f)
    , pendingReflectionBounceCount(0)
    , remainingPlayAreaBounces(0)
    , grazeCount(0)
    , alignWithVelocity(alignToVelocity)
    , active(true)
    , hasTexture(textureAvailableFor(type))
    , hasPendingReflectionSpawn(false)
{
    const BulletFrame frame = frameFor(type);
    paletteIndex = colorIndex % frame.colorCount;
    radius = frame.baseRadius * visualScale * BulletCollisionScale;
    const std::size_t colorsPerRow = type == BulletType::Laser ? 1
                                   : type == BulletType::LightOrb ? 4
                                   : type == BulletType::Dot ? 8
                                                             : frame.colorCount;
    const int textureLeft = static_cast<int>(paletteIndex % colorsPerRow)
                          * frame.colorStride;
    const int textureTop = frame.top
                         + static_cast<int>(paletteIndex / colorsPerRow) * frame.height;

    sprite.setTextureRect(sf::IntRect(
        { textureLeft, textureTop },
        { frame.width, frame.height }));
    sprite.setOrigin({ frame.width * 0.5f, frame.height * 0.5f });
    sprite.setPosition(currentPosition);
    sprite.setScale({ visualScale, visualScale });

    if (alignWithVelocity)
    {
        alignSpriteToVelocity();
    }
}

void Bullet::update(float dt)
{
    if (!active)
    {
        return;
    }

    const sf::Vector2f nextVelocity = currentVelocity + acceleration * dt;
    reflectionTimer = std::max(0.0f, reflectionTimer - dt);
    const float decelerationDot = currentVelocity.x * acceleration.x
                                + currentVelocity.y * acceleration.y;
    if (speedFloor > 0.0f && decelerationDot < 0.0f)
    {
        const float currentSpeed = std::sqrt(
            currentVelocity.x * currentVelocity.x
            + currentVelocity.y * currentVelocity.y);
        const float nextSpeed = std::sqrt(
            nextVelocity.x * nextVelocity.x
            + nextVelocity.y * nextVelocity.y);
        const float directionDot = currentVelocity.x * nextVelocity.x
                                 + currentVelocity.y * nextVelocity.y;

        if (currentSpeed > 0.0f
            && (nextSpeed <= speedFloor || directionDot <= 0.0f))
        {
            currentVelocity = currentVelocity / currentSpeed * speedFloor;
            acceleration = { 0.0f, 0.0f };
        }
        else
        {
            currentVelocity = nextVelocity;
        }
    }
    else
    {
        currentVelocity = nextVelocity;
    }
    currentPosition += currentVelocity * dt;

    if (remainingPlayAreaBounces > 0)
    {
        float marginX = radius;
        float marginY = radius;
        if (type == BulletType::Laser)
        {
            const sf::Vector2f scale = sprite.getScale();
            const float halfLength = 256.0f * std::abs(scale.x) * 0.46f;
            const float halfWidth = 16.0f * std::abs(scale.y) * 0.15f;
            sf::Vector2f axis = currentVelocity;
            const float speed = std::sqrt(axis.x * axis.x + axis.y * axis.y);
            if (speed > 0.0f)
            {
                axis /= speed;
                marginX = std::abs(axis.x) * halfLength + std::abs(axis.y) * halfWidth;
                marginY = std::abs(axis.y) * halfLength + std::abs(axis.x) * halfWidth;
            }
        }

        const float left = Constants::PlayAreaLeft + marginX;
        const float right = Constants::PlayAreaLeft + Constants::PlayAreaWidth - marginX;
        const float top = Constants::PlayAreaTop + marginY;
        const float bottom = Constants::PlayAreaTop + Constants::PlayAreaHeight - marginY;
        const sf::Vector2f incomingVelocity = currentVelocity;
        const sf::Vector2f incomingPosition = currentPosition;
        sf::Vector2f incomingAxis = incomingVelocity;
        const float incomingSpeed = std::sqrt(
            incomingAxis.x * incomingAxis.x + incomingAxis.y * incomingAxis.y);
        if (incomingSpeed > 0.0f)
        {
            incomingAxis /= incomingSpeed;
        }
        bool bounced = false;
        sf::Vector2f impactPosition = currentPosition;

        if (currentPosition.x < left && currentVelocity.x < 0.0f)
        {
            impactPosition = {
                Constants::PlayAreaLeft,
                currentPosition.y + incomingAxis.y * (marginX - radius)
            };
            currentPosition.x = left + (left - currentPosition.x);
            currentVelocity.x = -currentVelocity.x;
            bounced = true;
        }
        else if (currentPosition.x > right && currentVelocity.x > 0.0f)
        {
            impactPosition = {
                Constants::PlayAreaLeft + Constants::PlayAreaWidth,
                currentPosition.y + incomingAxis.y * (marginX - radius)
            };
            currentPosition.x = right - (currentPosition.x - right);
            currentVelocity.x = -currentVelocity.x;
            bounced = true;
        }

        if (currentPosition.y < top && currentVelocity.y < 0.0f)
        {
            impactPosition = {
                currentPosition.x + incomingAxis.x * (marginY - radius),
                Constants::PlayAreaTop
            };
            currentPosition.y = top + (top - currentPosition.y);
            currentVelocity.y = -currentVelocity.y;
            bounced = true;
        }
        else if (currentPosition.y > bottom && currentVelocity.y > 0.0f)
        {
            impactPosition = {
                currentPosition.x + incomingAxis.x * (marginY - radius),
                Constants::PlayAreaTop + Constants::PlayAreaHeight
            };
            currentPosition.y = bottom - (currentPosition.y - bottom);
            currentVelocity.y = -currentVelocity.y;
            bounced = true;
        }

        if (bounced)
        {
            if (type == BulletType::Laser)
            {
                reflectionPosition = impactPosition;
                reflectionVelocity = incomingVelocity;
                reflectionTimer = 0.65f;
                pendingReflectionVelocity = currentVelocity;
                sf::Vector2f reflectedAxis = pendingReflectionVelocity;
                const float reflectedSpeed = std::sqrt(
                    reflectedAxis.x * reflectedAxis.x + reflectedAxis.y * reflectedAxis.y);
                if (reflectedSpeed > 0.0f)
                {
                    reflectedAxis /= reflectedSpeed;
                }
                const sf::Vector2f scale = sprite.getScale();
                pendingReflectionPosition = impactPosition
                    - reflectedAxis * (256.0f * std::abs(scale.x) * 0.46f);
                pendingReflectionBounceCount = remainingPlayAreaBounces - 1;
                hasPendingReflectionSpawn = true;
                currentPosition = incomingPosition;
                currentVelocity = incomingVelocity;
                remainingPlayAreaBounces = 0;
            }
            else
            {
                --remainingPlayAreaBounces;
            }
        }
    }

    sprite.setPosition(currentPosition);

    if (alignWithVelocity)
    {
        alignSpriteToVelocity();
    }
    else if (angularVelocity != 0.0f)
    {
        sprite.rotate(sf::degrees(angularVelocity * dt));
    }

    if (isOutsidePlayArea())
    {
        active = false;
    }
}

void Bullet::render(sf::RenderWindow& window) const
{
    if (active && hasTexture)
    {
        if (type == BulletType::Laser && reflectionTimer > 0.0f)
        {
            const sf::Vector2f scale = sprite.getScale();
            const float effectAlpha = std::clamp(reflectionTimer / 0.65f, 0.0f, 1.0f);

            const float outerGlowRadius = (48.0f + (1.0f - effectAlpha) * 34.0f)
                                        * std::abs(scale.y);
            sf::CircleShape outerGlow(outerGlowRadius);
            outerGlow.setOrigin({ outerGlowRadius, outerGlowRadius });
            outerGlow.setPosition(reflectionPosition);
            outerGlow.setFillColor(sf::Color(38, 38, 165, static_cast<std::uint8_t>(185.0f * effectAlpha)));
            window.draw(outerGlow, sf::BlendAdd);

            if (reflectionEffectTextureAvailable)
            {
                sf::Sprite effect(reflectionEffectTexture);
                const float effectPhase = (1.0f - effectAlpha) * Pi * 2.0f;
                const float pulse = 1.0f + std::sin(effectPhase * 2.0f) * 0.10f;
                const sf::Vector2f shake = {
                    std::sin(effectPhase * 3.0f) * 1.8f,
                    std::cos(effectPhase * 2.3f) * 1.4f
                };
                const float effectScale = (2.85f + (1.0f - effectAlpha) * 1.45f)
                                        * std::abs(scale.y) * pulse;
                effect.setOrigin({ 16.0f, 16.0f });
                effect.setPosition(reflectionPosition + shake);
                effect.setScale({ effectScale, effectScale });
                effect.setRotation(sf::degrees(effectPhase * 22.0f));
                effect.setColor(sf::Color(90, 70, 255, static_cast<std::uint8_t>(255.0f * effectAlpha)));
                window.draw(effect, sf::BlendAdd);
            }
            else
            {
                const float glowRadius = 18.0f * std::abs(scale.y) * effectAlpha;
                sf::CircleShape glow(glowRadius);
                glow.setOrigin({ glowRadius, glowRadius });
                glow.setPosition(reflectionPosition);
                glow.setFillColor(sf::Color(150, 190, 255, static_cast<std::uint8_t>(150.0f * effectAlpha)));
                window.draw(glow, sf::BlendAdd);
            }
        }
        window.draw(sprite);
    }
}

BulletType Bullet::bulletType() const
{
    return type;
}

std::size_t Bullet::colorIndex() const
{
    return paletteIndex;
}

sf::Vector2f Bullet::position() const
{
    return currentPosition;
}

sf::Vector2f Bullet::velocity() const
{
    return currentVelocity;
}

float Bullet::collisionRadius() const
{
    return radius;
}

bool Bullet::isActive() const
{
    return active;
}

bool Bullet::collidesWithCircle(sf::Vector2f center, float circleRadius) const
{
    if (!active)
    {
        return false;
    }

    if (type == BulletType::Laser)
    {
        return laserCapsuleIntersectsCircle(center, circleRadius);
    }

    const sf::Vector2f difference = currentPosition - center;
    const float radiusSum = radius + circleRadius;
    return difference.x * difference.x + difference.y * difference.y <= radiusSum * radiusSum;
}

bool Bullet::updateGraze(sf::Vector2f center, float hitboxRadius, float grazeMargin)
{
    if (!active || grazeCount >= 5)
    {
        return false;
    }

    const bool inHitRange = collidesWithCircle(center, hitboxRadius);
    const bool inGrazeRange = !inHitRange && collidesWithCircle(center, hitboxRadius + grazeMargin);

    // 涓滄柟绯绘摝寮规寜甯х粨绠楋細鍙杩欎竴甯т綅浜庢摝寮硅杽鍦堝唴锛屽氨澧炲姞涓€娆★拷?    // 涓洪伩鍏嶅悓涓€棰楁參寮规棤闄愬埛鍒嗭紝姣忛寮规渶澶氱疮璁′簲娆℃摝寮癸拷?    if (inGrazeRange)
    {
        ++grazeCount;
        return true;
    }

    return false;
}

bool Bullet::consumeReflectionSpawn(sf::Vector2f& position, sf::Vector2f& velocity, int& bounceCount)
{
    if (!hasPendingReflectionSpawn)
    {
        return false;
    }

    position = pendingReflectionPosition;
    velocity = pendingReflectionVelocity;
    bounceCount = std::max(0, pendingReflectionBounceCount);
    hasPendingReflectionSpawn = false;
    return true;
}

void Bullet::setPosition(sf::Vector2f value)
{
    currentPosition = value;
    sprite.setPosition(currentPosition);
}

void Bullet::setVelocity(sf::Vector2f value)
{
    currentVelocity = value;

    if (alignWithVelocity)
    {
        alignSpriteToVelocity();
    }
}

void Bullet::setAcceleration(sf::Vector2f value)
{
    acceleration = value;
}

void Bullet::setSpeedFloor(float value)
{
    speedFloor = std::max(0.0f, value);
}

void Bullet::setAngularVelocity(float degreesPerSecond)
{
    angularVelocity = degreesPerSecond;
}

void Bullet::setPlayAreaBounceCount(int count)
{
    remainingPlayAreaBounces = std::max(0, count);
}

void Bullet::deactivate()
{
    active = false;
}

std::size_t Bullet::availableColorCount(BulletType type)
{
    return frameFor(type).colorCount;
}

void Bullet::loadSharedTextures()
{
    if (textureLoadAttempted)
    {
        return;
    }

    textureLoadAttempted = true;
    const std::array<std::filesystem::path, 3> bullet1Candidates = {
        "assets/bullet/bullet1.png",
        "Emu/assets/bullet/bullet1.png",
        "../../Emu/assets/bullet/bullet1.png"
    };
    const std::array<std::filesystem::path, 3> bullet2Candidates = {
        "assets/bullet/bullet2.png",
        "Emu/assets/bullet/bullet2.png",
        "../../Emu/assets/bullet/bullet2.png"
    };
    const std::array<std::filesystem::path, 3> bullet4Candidates = {
        "assets/bullet/bullet4.png",
        "Emu/assets/bullet/bullet4.png",
        "../../Emu/assets/bullet/bullet4.png"
    };
    const std::array<std::filesystem::path, 3> laser1Candidates = {
        "assets/bullet/laser1.png",
        "Emu/assets/bullet/laser1.png",
        "../../Emu/assets/bullet/laser1.png"
    };
    const std::array<std::filesystem::path, 3> reflectionEffectCandidates = {
        "assets/effect/eff_charge.png",
        "Emu/assets/effect/eff_charge.png",
        "../../Emu/assets/effect/eff_charge.png"
    };

    bullet1TextureAvailable = loadFirstExisting(bullet1Texture, bullet1Candidates);
    bullet2TextureAvailable = loadFirstExisting(bullet2Texture, bullet2Candidates);
    bullet4TextureAvailable = loadFirstExisting(bullet4Texture, bullet4Candidates);
    laser1TextureAvailable = loadFirstExisting(laser1Texture, laser1Candidates);
    reflectionEffectTextureAvailable = loadFirstExisting(reflectionEffectTexture, reflectionEffectCandidates);

    if (!bullet1TextureAvailable)
    {
        std::cerr << "Failed to load enemy bullet atlas: assets/bullet/bullet1.png\n";
    }
    if (!bullet2TextureAvailable)
    {
        std::cerr << "Failed to load enemy bullet atlas: assets/bullet/bullet2.png\n";
    }
    if (!bullet4TextureAvailable)
    {
        std::cerr << "Failed to load enemy bullet atlas: assets/bullet/bullet4.png\n";
    }
    if (!laser1TextureAvailable)
    {
        std::cerr << "Failed to load enemy bullet atlas: assets/bullet/laser1.png\n";
    }
    if (!reflectionEffectTextureAvailable)
    {
        std::cerr << "Failed to load reflection effect: assets/effect/eff_charge.png\n";
    }
}

sf::Texture& Bullet::textureFor(BulletType type)
{
    loadSharedTextures();

    switch (frameFor(type).atlas)
    {
    case BulletAtlas::Bullet1:
        return bullet1Texture;
    case BulletAtlas::Bullet2:
        return bullet2Texture;
    case BulletAtlas::Bullet4:
        return bullet4Texture;
    case BulletAtlas::Laser1:
        return laser1Texture;
    }

    return bullet1Texture;
}

bool Bullet::textureAvailableFor(BulletType type)
{
    loadSharedTextures();

    switch (frameFor(type).atlas)
    {
    case BulletAtlas::Bullet1:
        return bullet1TextureAvailable;
    case BulletAtlas::Bullet2:
        return bullet2TextureAvailable;
    case BulletAtlas::Bullet4:
        return bullet4TextureAvailable;
    case BulletAtlas::Laser1:
        return laser1TextureAvailable;
    }

    return false;
}

void Bullet::alignSpriteToVelocity()
{
    if (currentVelocity.x == 0.0f && currentVelocity.y == 0.0f)
    {
        return;
    }

    if (type == BulletType::Laser)
    {
        const float angle = std::atan2(currentVelocity.y, currentVelocity.x)
                          * 180.0f / Pi;
        sprite.setRotation(sf::degrees(angle));
        return;
    }

    const float angle = std::atan2(currentVelocity.x, -currentVelocity.y)
                      * 180.0f / Pi;
    sprite.setRotation(sf::degrees(angle));
}

bool Bullet::laserCapsuleIntersectsCircle(sf::Vector2f center, float circleRadius) const
{
    const sf::Vector2f scale = sprite.getScale();
    const float halfLength = 256.0f * std::abs(scale.x) * 0.42f;
    const float halfWidth = 16.0f * std::abs(scale.y) * 0.10f;
    sf::Vector2f axis = currentVelocity;
    const float speed = std::sqrt(axis.x * axis.x + axis.y * axis.y);
    if (speed <= 0.0f)
    {
        axis = { 1.0f, 0.0f };
    }
    else
    {
        axis /= speed;
    }

    const sf::Vector2f start = currentPosition - axis * halfLength;
    const sf::Vector2f end = currentPosition + axis * halfLength;
    const sf::Vector2f segment = end - start;
    const float segmentLengthSquared = segment.x * segment.x + segment.y * segment.y;
    const float t = segmentLengthSquared > 0.0f
        ? std::clamp(
            ((center.x - start.x) * segment.x + (center.y - start.y) * segment.y)
                / segmentLengthSquared,
            0.0f,
            1.0f)
        : 0.0f;
    const sf::Vector2f nearest = start + segment * t;
    const sf::Vector2f difference = center - nearest;
    const float allowedDistance = circleRadius + halfWidth;
    return difference.x * difference.x + difference.y * difference.y
        <= allowedDistance * allowedDistance;
}

bool Bullet::isOutsidePlayArea() const
{
    const float left = Constants::PlayAreaLeft - RemovalMargin;
    const float right = Constants::PlayAreaLeft + Constants::PlayAreaWidth + RemovalMargin;
    const float top = Constants::PlayAreaTop - RemovalMargin;
    const float bottom = Constants::PlayAreaTop + Constants::PlayAreaHeight + RemovalMargin;

    return currentPosition.x < left
        || currentPosition.x > right
        || currentPosition.y < top
        || currentPosition.y > bottom;
}
