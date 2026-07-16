#include "WispEnemy.h"

#include "../core/Constants.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <random>

namespace
{
    constexpr int FrameSize = 32;
    constexpr int FrameCount = 8;
    constexpr float EnemyScale = 2.0f;
    constexpr float MaxHealth = 35.0f;
    constexpr float EnemyHitRadius = 15.0f;
    constexpr float MoveSpeed = 100.0f;
    constexpr float FrameDuration = 0.08f;
    constexpr float HitFlashDuration = 0.06f;

    float startX()
    {
        return Constants::PlayAreaLeft - 42.0f;
    }

    float endX()
    {
        return Constants::PlayAreaLeft + Constants::PlayAreaWidth + 42.0f;
    }

    int randomFrameDifferentFrom(int currentFrame)
    {
        static std::mt19937 engine(std::random_device{}());
        static std::uniform_int_distribution<int> distribution(0, FrameCount - 1);

        int nextFrame = distribution(engine);
        if (nextFrame == currentFrame)
        {
            nextFrame = (nextFrame + 1) % FrameCount;
        }

        return nextFrame;
    }
}

WispEnemy::WispEnemy(std::size_t colorIndex, float pathY, float startDelay)
    : texture()
    , sprite(texture)
    , hasTexture(false)
    , active(true)
    , motionMode(MotionMode::Crossing)
    , colorIndex(colorIndex % 4)
    , appearPosition({ startX(), pathY })
    , pathY(pathY)
    , startDelay(std::max(0.0f, startDelay))
    , lifeDuration(999.0f)
    , elapsedTime(0.0f)
    , animationTime(0.0f)
    , hitFlashTime(0.0f)
    , health(MaxHealth)
    , animationFrame(randomFrameDifferentFrom(0))
{
    loadTexture();

    sprite.setOrigin({ FrameSize * 0.5f, FrameSize * 0.5f });
    sprite.setScale({ EnemyScale, EnemyScale });
    sprite.setRotation(sf::degrees(-90.0f));
    sprite.setPosition({ startX(), pathY });
    updateTextureRect();
}

WispEnemy::WispEnemy(std::size_t colorIndex,
                     sf::Vector2f position,
                     float delay,
                     float duration)
    : texture()
    , sprite(texture)
    , hasTexture(false)
    , active(true)
    , motionMode(MotionMode::Appearing)
    , colorIndex(colorIndex % 4)
    , appearPosition(position)
    , pathY(position.y)
    , startDelay(std::max(0.0f, delay))
    , lifeDuration(std::max(0.1f, duration))
    , elapsedTime(0.0f)
    , animationTime(0.0f)
    , hitFlashTime(0.0f)
    , health(MaxHealth)
    , animationFrame(randomFrameDifferentFrom(0))
{
    loadTexture();

    sprite.setOrigin({ FrameSize * 0.5f, FrameSize * 0.5f });
    sprite.setScale({ EnemyScale, EnemyScale });
    sprite.setRotation(sf::degrees(-90.0f));
    sprite.setPosition(appearPosition);
    updateTextureRect();
}

void WispEnemy::update(float dt)
{
    if (!active)
    {
        return;
    }

    elapsedTime += dt;
    hitFlashTime = std::max(0.0f, hitFlashTime - dt);

    if (elapsedTime < startDelay)
    {
        return;
    }

    const float movementTime = elapsedTime - startDelay;
    if (motionMode == MotionMode::Crossing)
    {
        const float x = startX() + movementTime * MoveSpeed;
        const float y = pathY + std::sin(movementTime * 3.1f) * 8.0f;
        sprite.setPosition({ x, y });

        if (x >= endX())
        {
            active = false;
        }
    }
    else
    {
        sprite.setPosition({
            appearPosition.x + std::sin(movementTime * 3.8f) * 6.0f,
            appearPosition.y + std::sin(movementTime * 2.7f) * 5.0f
        });

        if (movementTime >= lifeDuration)
        {
            active = false;
        }
    }

    animationTime += dt;
    while (animationTime >= FrameDuration)
    {
        animationTime -= FrameDuration;
        animationFrame = randomFrameDifferentFrom(animationFrame);
        updateTextureRect();
    }

    sprite.setColor(hitFlashTime > 0.0f
        ? sf::Color(255, 180, 180)
        : sf::Color::White);

}

void WispEnemy::render(sf::RenderWindow& window) const
{
    if (!hasTexture || !active || elapsedTime < startDelay)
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
                + viewport.size.y * Constants::PlayAreaTop / Constants::WindowHeight
        },
        {
            viewport.size.x * Constants::PlayAreaWidth / Constants::WindowWidth,
            viewport.size.y * Constants::PlayAreaHeight / Constants::WindowHeight
        }));
    window.setView(clippedView);
    window.draw(sprite);
    window.setView(previousView);
}

bool WispEnemy::takeDamage(float damage)
{
    if (!isAttackable() || damage <= 0.0f)
    {
        return false;
    }

    health -= damage;
    hitFlashTime = HitFlashDuration;

    if (health <= 0.0f)
    {
        active = false;
        return true;
    }

    return false;
}

bool WispEnemy::isActive() const
{
    return active;
}

bool WispEnemy::isAttackable() const
{
    if (!active || elapsedTime < startDelay)
    {
        return false;
    }

    if (motionMode == MotionMode::Appearing)
    {
        return true;
    }

    return sprite.getPosition().x >= Constants::PlayAreaLeft - EnemyHitRadius
        && sprite.getPosition().x <= Constants::PlayAreaLeft
            + Constants::PlayAreaWidth
            + EnemyHitRadius;
}

sf::Vector2f WispEnemy::position() const
{
    return sprite.getPosition();
}

float WispEnemy::hitRadius() const
{
    return EnemyHitRadius;
}

void WispEnemy::loadTexture()
{
    const std::array<std::filesystem::path, 3> candidates = {
        "assets/enemy/enemy2.png",
        "Emu/assets/enemy/enemy2.png",
        "../../Emu/assets/enemy/enemy2.png"
    };

    for (const auto& path : candidates)
    {
        if (texture.loadFromFile(path))
        {
            hasTexture = true;
            texture.setSmooth(false);
            sprite.setTexture(texture, true);
            return;
        }
    }
}

void WispEnemy::updateTextureRect()
{
    sprite.setTextureRect(sf::IntRect(
        { animationFrame * FrameSize, static_cast<int>(colorIndex) * FrameSize },
        { FrameSize, FrameSize }));
}
