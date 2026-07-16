#include "SmallFairyEnemy.h"

#include "../core/Constants.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>

namespace
{
    constexpr int FrameSize = 32;
    constexpr int FirstColorRow = 10;
    constexpr float EnemyScale = 2.0f;
    constexpr float MaxHealth = 120.0f;
    constexpr float EnemyHitRadius = 18.0f;
    constexpr float EnterDuration = 2.35f;
    constexpr float WaitDuration = 2.0f;
    constexpr float PrepareLeaveDuration = 0.18f;
    constexpr float LeaveDuration = 5.2f;
    constexpr float IdleFrameDuration = 0.13f;
    constexpr float MoveFrameDuration = 0.10f;
    constexpr float HitFlashDuration = 0.06f;
    constexpr float MovingDamageRate = 0.35f;

    float smoothStep(float value)
    {
        const float t = std::clamp(value, 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    }

    float lerp(float from, float to, float t)
    {
        return from + (to - from) * t;
    }

    float leftOutsideX()
    {
        return Constants::PlayAreaLeft - 48.0f;
    }

    float rightOutsideX()
    {
        return Constants::PlayAreaLeft + Constants::PlayAreaWidth + 48.0f;
    }
}

SmallFairyEnemy::SmallFairyEnemy(std::size_t colorIndex, sf::Vector2f waitPosition)
    : SmallFairyEnemy(colorIndex, waitPosition, WaitDuration, true)
{
}

SmallFairyEnemy::SmallFairyEnemy(std::size_t colorIndex,
                                 sf::Vector2f waitPosition,
                                 float waitDuration,
                                 bool enterFromLeft)
    : texture()
    , sprite(texture)
    , hasTexture(false)
    , phase(Phase::Entering)
    , colorIndex(colorIndex % 4)
    , waitPoint(waitPosition)
    , waitDuration(std::max(0.1f, waitDuration))
    , enterFromLeft(enterFromLeft)
    , phaseTime(0.0f)
    , animationTime(0.0f)
    , hitFlashTime(0.0f)
    , health(MaxHealth)
    , animationFrame(0)
{
    loadTexture();
    sprite.setOrigin({ FrameSize * 0.5f, FrameSize * 0.5f });
    sprite.setScale({ enterFromLeft ? EnemyScale : -EnemyScale, EnemyScale });
    sprite.setPosition({ enterFromLeft ? leftOutsideX() : rightOutsideX(), waitPoint.y });
    updateTextureRect();
}

void SmallFairyEnemy::update(float dt)
{
    if (phase == Phase::Dead)
    {
        return;
    }

    phaseTime += dt;
    hitFlashTime = std::max(0.0f, hitFlashTime - dt);
    updateMovement(dt);
    updateAnimation(dt);

    sprite.setColor(hitFlashTime > 0.0f
        ? sf::Color(255, 180, 180)
        : sf::Color::White);
}

void SmallFairyEnemy::render(sf::RenderWindow& window) const
{
    if (!hasTexture || phase == Phase::Dead)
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

bool SmallFairyEnemy::takeDamage(float damage)
{
    if (!isAttackable() || damage <= 0.0f)
    {
        return false;
    }

    const float actualDamage = phase == Phase::Waiting
        ? damage
        : damage * MovingDamageRate;
    health -= actualDamage;
    hitFlashTime = HitFlashDuration;

    if (health <= 0.0f)
    {
        phase = Phase::Dead;
        return true;
    }

    return false;
}

bool SmallFairyEnemy::isActive() const
{
    return phase != Phase::Dead;
}

bool SmallFairyEnemy::isAttackable() const
{
    return phase == Phase::Entering
        || phase == Phase::Waiting
        || phase == Phase::PreparingToLeave
        || phase == Phase::Leaving;
}

sf::Vector2f SmallFairyEnemy::position() const
{
    return sprite.getPosition();
}

float SmallFairyEnemy::hitRadius() const
{
    return EnemyHitRadius;
}

void SmallFairyEnemy::loadTexture()
{
    const std::array<std::filesystem::path, 3> candidates = {
        "assets/enemy/enemy.png",
        "Emu/assets/enemy/enemy.png",
        "../../Emu/assets/enemy/enemy.png"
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

void SmallFairyEnemy::updateMovement(float dt)
{
    sf::Vector2f current = sprite.getPosition();

    if (phase == Phase::Entering)
    {
        const float progress = smoothStep(phaseTime / EnterDuration);
        const float start = enterFromLeft ? leftOutsideX() : rightOutsideX();
        current.x = lerp(start, waitPoint.x, progress);
        current.y = waitPoint.y - std::sin(progress * 3.1415926f) * 10.0f;
        sprite.setPosition(current);

        if (phaseTime >= EnterDuration)
        {
            phase = Phase::Waiting;
            phaseTime = 0.0f;
            animationFrame = 0;
            animationTime = 0.0f;
            sprite.setPosition(waitPoint);
        }
        return;
    }

    if (phase == Phase::Waiting)
    {
        sprite.setPosition({
            waitPoint.x,
            waitPoint.y + std::sin(phaseTime * 2.4f) * 3.0f
        });

        if (phaseTime >= waitDuration)
        {
            phase = Phase::PreparingToLeave;
            phaseTime = 0.0f;
            animationFrame = 0;
            animationTime = 0.0f;
        }
        return;
    }

    if (phase == Phase::PreparingToLeave)
    {
        if (phaseTime >= PrepareLeaveDuration)
        {
            phase = Phase::Leaving;
            phaseTime = 0.0f;
            animationFrame = 0;
            animationTime = 0.0f;
        }
        return;
    }

    if (phase == Phase::Leaving)
    {
        const float progress = smoothStep(phaseTime / LeaveDuration);
        const float end = enterFromLeft ? rightOutsideX() : leftOutsideX();
        current.x = lerp(waitPoint.x, end, progress);
        current.y = waitPoint.y - std::sin(progress * 3.1415926f) * 8.0f;
        sprite.setPosition(current);

        if (phaseTime >= LeaveDuration)
        {
            phase = Phase::Dead;
        }
    }
}

void SmallFairyEnemy::updateAnimation(float dt)
{
    const float frameDuration = phase == Phase::Waiting
        ? IdleFrameDuration
        : MoveFrameDuration;
    const int frameCount = phase == Phase::Waiting ? 4
                         : phase == Phase::PreparingToLeave ? 1
                                                            : 4;

    animationTime += dt;
    while (animationTime >= frameDuration)
    {
        animationTime -= frameDuration;
        animationFrame = (animationFrame + 1) % frameCount;
        updateTextureRect();
    }

    if (phase == Phase::PreparingToLeave)
    {
        animationFrame = 0;
        updateTextureRect();
    }
}

void SmallFairyEnemy::updateTextureRect()
{
    const int row = FirstColorRow + static_cast<int>(colorIndex);
    int column = 0;

    if (phase == Phase::Waiting)
    {
        column = animationFrame % 4;
    }
    else if (phase == Phase::PreparingToLeave)
    {
        column = 4;
    }
    else
    {
        column = 8 + animationFrame % 4;
    }

    sprite.setTextureRect(sf::IntRect(
        { column * FrameSize, row * FrameSize },
        { FrameSize, FrameSize }));
}
