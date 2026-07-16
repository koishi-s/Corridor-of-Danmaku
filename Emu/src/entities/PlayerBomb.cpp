#include "PlayerBomb.h"

#include "../core/Constants.h"
#include "../core/InputManager.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>

namespace
{
    constexpr float Pi = 3.14159265358979323846f;
    constexpr float BombDuration = 5.0f;
    constexpr float BombFadeInDuration = 0.22f;
    constexpr float BombFadeOutDuration = 0.35f;
    constexpr float BombEmitterOffsetY = 28.0f;
    constexpr float MaximumTiltAngle = 13.0f;
    constexpr float TiltSpeed = 10.0f;

    constexpr float BeamTextureLength = 256.0f;
    constexpr float BeamTextureWidth = 128.0f;
    constexpr float OuterBeamWidth = 500.0f;
    constexpr float InnerBeamWidth = 400.0f;
    constexpr float CollisionWidth = 385.0f;

    constexpr float ShockwaveInterval = 0.34f;
    constexpr float ShockwaveLifetime = 1.0f;
    constexpr std::size_t MaximumShockwaveCount = 3;
    constexpr float ShockwaveTextureWidth = 96.0f;
    constexpr float ShockwaveTextureHeight = 256.0f;

    template <std::size_t Size>
    bool loadFirstExisting(sf::Texture& texture,
                           const std::array<std::filesystem::path, Size>& candidates)
    {
        for (const auto& path : candidates)
        {
            if (texture.loadFromFile(path))
            {
                return true;
            }
        }

        return false;
    }
}

PlayerBomb::PlayerBomb()
    : beamTexture()
    , shockwaveTexture()
    , hasBeamTexture(false)
    , hasShockwaveTexture(false)
    , active(false)
    , elapsedTime(0.0f)
    , shockwaveTimer(0.0f)
    , angleDegrees(0.0f)
    , origin(0.0f, 0.0f)
    , shockwaves()
{
    loadTextures();
}

void PlayerBomb::activate(const Player& player)
{
    if (active)
    {
        return;
    }

    active = true;
    elapsedTime = 0.0f;
    shockwaveTimer = ShockwaveInterval;
    angleDegrees = 0.0f;
    origin = player.position() + sf::Vector2f{ 0.0f, BombEmitterOffsetY };
    shockwaves.clear();
}

void PlayerBomb::update(float dt, const Player& player)
{
    if (!active)
    {
        return;
    }

    elapsedTime += dt;
    origin = player.position() + sf::Vector2f{ 0.0f, BombEmitterOffsetY };

    float targetAngle = 0.0f;
    const bool movingLeft = InputManager::isKeyDown(sf::Keyboard::Key::Left);
    const bool movingRight = InputManager::isKeyDown(sf::Keyboard::Key::Right);

    if (movingLeft != movingRight)
    {
        targetAngle = movingLeft ? -MaximumTiltAngle : MaximumTiltAngle;
    }

    const float angleDifference = targetAngle - angleDegrees;
    const float angleStep = TiltSpeed * dt;
    angleDegrees += std::clamp(angleDifference, -angleStep, angleStep);

    for (auto& shockwave : shockwaves)
    {
        shockwave.age += dt;
    }

    shockwaves.erase(
        std::remove_if(shockwaves.begin(), shockwaves.end(),
            [](const Shockwave& shockwave)
            {
                return shockwave.age >= ShockwaveLifetime;
            }),
        shockwaves.end());

    shockwaveTimer += dt;
    while (shockwaveTimer >= ShockwaveInterval
           && shockwaves.size() < MaximumShockwaveCount)
    {
        shockwaveTimer -= ShockwaveInterval;
        shockwaves.push_back({ 0.0f });
    }

    if (elapsedTime >= BombDuration)
    {
        active = false;
        shockwaves.clear();
    }
}

void PlayerBomb::render(sf::RenderWindow& window) const
{
    if (!active)
    {
        return;
    }

    const sf::View previousView = window.getView();
    sf::View clippedView = previousView;
    const sf::FloatRect viewport = previousView.getViewport();

    clippedView.setScissor(sf::FloatRect(
        {
            viewport.position.x
                + viewport.size.x * Constants::PlayAreaLeft / Constants::WindowWidth,
            viewport.position.y
        },
        {
            viewport.size.x * Constants::PlayAreaWidth / Constants::WindowWidth,
            viewport.size.y
        }));
    window.setView(clippedView);

    renderBeam(window);
    renderShockwaves(window);

    window.setView(previousView);
}

bool PlayerBomb::isActive() const
{
    return active;
}

bool PlayerBomb::hitsCircle(sf::Vector2f center, float radius) const
{
    if (!active || visualStrength() <= 0.05f)
    {
        return false;
    }

    const sf::Vector2f beamDirection = direction();
    const sf::Vector2f sideDirection{ -beamDirection.y, beamDirection.x };
    const sf::Vector2f relative = center - origin;
    const float length = beamLength();
    const float halfWidth = CollisionWidth * visualStrength() * 0.5f;

    const float along = relative.x * beamDirection.x + relative.y * beamDirection.y;
    const float sideways = relative.x * sideDirection.x + relative.y * sideDirection.y;
    const float nearestAlong = std::clamp(along, 0.0f, length);
    const float nearestSide = std::clamp(sideways, -halfWidth, halfWidth);
    const float deltaAlong = along - nearestAlong;
    const float deltaSide = sideways - nearestSide;

    return deltaAlong * deltaAlong + deltaSide * deltaSide <= radius * radius;
}

void PlayerBomb::loadTextures()
{
    const std::array<std::filesystem::path, 3> beamCandidates = {
        "assets/player/pl01/pl01b.png",
        "Emu/assets/player/pl01/pl01b.png",
        "../../Emu/assets/player/pl01/pl01b.png"
    };

    const std::array<std::filesystem::path, 3> shockwaveCandidates = {
        "assets/player/pl01/pl01b2.png",
        "Emu/assets/player/pl01/pl01b2.png",
        "../../Emu/assets/player/pl01/pl01b2.png"
    };

    hasBeamTexture = loadFirstExisting(beamTexture, beamCandidates);
    hasShockwaveTexture = loadFirstExisting(shockwaveTexture, shockwaveCandidates);

    if (hasBeamTexture)
    {
        beamTexture.setSmooth(true);
    }
    if (hasShockwaveTexture)
    {
        shockwaveTexture.setSmooth(true);
    }
}

sf::Vector2f PlayerBomb::direction() const
{
    const float radians = angleDegrees * Pi / 180.0f;
    return { std::sin(radians), -std::cos(radians) };
}

float PlayerBomb::beamLength() const
{
    const sf::Vector2f beamDirection = direction();
    const float upwardAmount = std::max(0.1f, -beamDirection.y);
    return std::max(0.0f, origin.y - Constants::PlayAreaTop + 32.0f) / upwardAmount;
}

float PlayerBomb::visualStrength() const
{
    const float fadeIn = std::min(1.0f, elapsedTime / BombFadeInDuration);
    const float fadeOut = std::min(1.0f, (BombDuration - elapsedTime) / BombFadeOutDuration);
    return std::clamp(std::min(fadeIn, fadeOut), 0.0f, 1.0f);
}

void PlayerBomb::renderBeam(sf::RenderWindow& window) const
{
    if (!hasBeamTexture)
    {
        return;
    }

    const float strength = visualStrength();
    const float lengthScale = beamLength() / BeamTextureLength;
    const float pulse = 1.0f + std::sin(elapsedTime * 12.0f) * 0.035f;
    const float rotation = -90.0f + angleDegrees;

    sf::Sprite outerBeam(beamTexture);
    outerBeam.setOrigin({ 0.0f, BeamTextureWidth * 0.5f });
    outerBeam.setPosition(origin);
    outerBeam.setRotation(sf::degrees(rotation));
    outerBeam.setScale({ lengthScale, OuterBeamWidth * strength * pulse / BeamTextureWidth });
    outerBeam.setColor(sf::Color(150, 205, 255,
        static_cast<std::uint8_t>(125.0f * strength)));
    window.draw(outerBeam, sf::BlendAdd);

    sf::Sprite innerBeam(beamTexture);
    innerBeam.setOrigin({ 0.0f, BeamTextureWidth * 0.5f });
    innerBeam.setPosition(origin);
    innerBeam.setRotation(sf::degrees(rotation));
    innerBeam.setScale({ lengthScale, InnerBeamWidth * strength / BeamTextureWidth });
    innerBeam.setColor(sf::Color(78, 72, 220,
        static_cast<std::uint8_t>(215.0f * strength)));
    window.draw(innerBeam, sf::BlendAdd);
}

void PlayerBomb::renderShockwaves(sf::RenderWindow& window) const
{
    if (!hasShockwaveTexture)
    {
        return;
    }

    const sf::Vector2f beamDirection = direction();
    const float length = beamLength();
    const float strength = visualStrength();

    for (const auto& shockwave : shockwaves)
    {
        const float progress = std::clamp(shockwave.age / ShockwaveLifetime, 0.0f, 1.0f);
        const float distance = 20.0f + progress * std::max(0.0f, length - 40.0f);
        const float growth = progress * progress * (3.0f - 2.0f * progress);
        const float alongScale = 0.48f + growth * 1.12f;
        const float transverseScale = 1.74f + growth * 1.12f;
        const float lifeAlpha = std::sin(progress * Pi) * strength;
        const auto alpha = static_cast<std::uint8_t>(190.0f * lifeAlpha);
        const sf::Vector2f position = origin + beamDirection * distance;

        for (const float mirror : { -1.0f, 1.0f })
        {
            sf::Sprite wave(shockwaveTexture);
            wave.setOrigin({ ShockwaveTextureWidth * 0.5f, ShockwaveTextureHeight * 0.5f });
            wave.setPosition(position);
            wave.setRotation(sf::degrees(angleDegrees - 90.0f));
            wave.setScale({ alongScale, transverseScale * mirror });
            wave.setColor(sf::Color(155, 190, 255, alpha));
            window.draw(wave, sf::BlendAdd);
        }
    }
}
