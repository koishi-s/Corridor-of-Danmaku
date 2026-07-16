#include "YinYangEnemy.h"

#include "../core/Constants.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>

namespace
{
    constexpr int FrameSize = 32;
    constexpr int BodyRow = 8;
    constexpr int RingRow = 9;
    constexpr int FirstColorColumn = 4;
    constexpr float EnemyScale = 2.0f;
    constexpr float MaxHealth = 180.0f;
    constexpr float EnemyHitRadius = 20.0f;
    constexpr float MoveSpeed = 90.0f;
    constexpr float RingRotationSpeed = 700.0f;
    constexpr float BodyOffsetY = 1.0f;
    constexpr float RingOffsetY = 5.0f;
    constexpr float HitFlashDuration = 0.07f;

    float startX()
    {
        return Constants::PlayAreaLeft - 52.0f;
    }

    float endX()
    {
        return Constants::PlayAreaLeft + Constants::PlayAreaWidth + 52.0f;
    }
}

YinYangEnemy::YinYangEnemy(std::size_t colorIndex, float pathY, float startDelay)
    : texture()
    , bodySprite(texture)
    , ringSprite(texture)
    , hasTexture(false)
    , active(true)
    , motionMode(MotionMode::Crossing)
    , colorIndex(colorIndex % 4)
    , centerPosition({ startX(), pathY })
    , hoverPosition({ startX(), pathY })
    , pathY(pathY)
    , startDelay(std::max(0.0f, startDelay))
    , lifeDuration(999.0f)
    , elapsedTime(0.0f)
    , ringAngle(0.0f)
    , hitFlashTime(0.0f)
    , health(MaxHealth)
    , invincibleDuration(0.0f)
    , leaveDownward(false)
{
    loadTexture();

    bodySprite.setOrigin({ FrameSize * 0.5f, FrameSize * 0.5f });
    ringSprite.setOrigin({ FrameSize * 0.5f, FrameSize * 0.5f });
    bodySprite.setScale({ EnemyScale, EnemyScale });
    ringSprite.setScale({ EnemyScale, EnemyScale });

    updateTextureRects();
    updateSpriteTransforms();
}

YinYangEnemy::YinYangEnemy(std::size_t colorIndex,
                           sf::Vector2f position,
                           float delay,
                           float duration)
    : YinYangEnemy(colorIndex, position, delay, duration, false)
{
}

YinYangEnemy::YinYangEnemy(std::size_t colorIndex,
                           sf::Vector2f position,
                           float delay,
                           float duration,
                           bool leaveDownward)
    : texture()
    , bodySprite(texture)
    , ringSprite(texture)
    , hasTexture(false)
    , active(true)
    , motionMode(MotionMode::Hovering)
    , colorIndex(colorIndex % 4)
    , centerPosition(leaveDownward ? position : sf::Vector2f{ position.x, Constants::PlayAreaTop - 48.0f })
    , hoverPosition(position)
    , pathY(position.y)
    , startDelay(std::max(0.0f, delay))
    , lifeDuration(std::max(0.1f, duration))
    , elapsedTime(0.0f)
    , ringAngle(0.0f)
    , hitFlashTime(0.0f)
    , health(MaxHealth)
    , invincibleDuration(0.0f)
    , leaveDownward(leaveDownward)
{
    loadTexture();

    bodySprite.setOrigin({ FrameSize * 0.5f, FrameSize * 0.5f });
    ringSprite.setOrigin({ FrameSize * 0.5f, FrameSize * 0.5f });
    bodySprite.setScale({ EnemyScale, EnemyScale });
    ringSprite.setScale({ EnemyScale, EnemyScale });

    updateTextureRects();
    updateSpriteTransforms();
}

void YinYangEnemy::update(float dt)
{
    if (!active)
    {
        return;
    }

    elapsedTime += dt;
    hitFlashTime = std::max(0.0f, hitFlashTime - dt);

    if (elapsedTime >= startDelay)
    {
        const float movementTime = elapsedTime - startDelay;

        if (motionMode == MotionMode::Crossing)
        {
            centerPosition.x = startX() + movementTime * MoveSpeed;
            centerPosition.y = pathY + std::sin(movementTime * 2.7f) * 5.0f;

            if (centerPosition.x >= endX())
            {
                active = false;
                return;
            }
        }
        else
        {
            const float EnterDuration = leaveDownward ? 0.0f : 0.8f;
            const float LeaveDuration = leaveDownward ? 5.0f : 1.2f;

            if (movementTime < EnterDuration)
            {
                const float t = std::clamp(movementTime / EnterDuration, 0.0f, 1.0f);
                const float smooth = t * t * (3.0f - 2.0f * t);
                centerPosition.x = hoverPosition.x;
                centerPosition.y = hoverPosition.y - (1.0f - smooth) * 70.0f;
            }
            else if (movementTime < lifeDuration)
            {
                const float hoverTime = movementTime - EnterDuration;
                centerPosition.x = leaveDownward
                    ? hoverPosition.x
                    : hoverPosition.x + std::sin(hoverTime * 2.3f) * 15.0f;
                centerPosition.y = leaveDownward
                    ? hoverPosition.y
                    : hoverPosition.y + std::sin(hoverTime * 2.9f) * 12.0f;
            }
            else
            {
                const float t = std::clamp((movementTime - lifeDuration) / LeaveDuration, 0.0f, 1.0f);
                const float smooth = t * t * (3.0f - 2.0f * t);
                const float hoverTime = std::max(0.0f, lifeDuration - EnterDuration);
                const sf::Vector2f leaveStart = {
                    leaveDownward
                        ? hoverPosition.x
                        : hoverPosition.x + std::sin(hoverTime * 2.3f) * 15.0f,
                    leaveDownward
                        ? hoverPosition.y
                        : hoverPosition.y + std::sin(hoverTime * 2.9f) * 12.0f
                };
                const float centerX = Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f;
                centerPosition.x = leaveDownward
                    ? leaveStart.x + (centerX - leaveStart.x) * smooth
                    : leaveStart.x;
                const float leaveTargetY = Constants::PlayAreaTop + Constants::PlayAreaHeight + 96.0f;
                centerPosition.y = leaveDownward
                    ? leaveStart.y + (leaveTargetY - leaveStart.y) * t
                    : leaveStart.y - t * 92.0f;

                if (t >= 1.0f)
                {
                    active = false;
                    return;
                }
            }
        }

        ringAngle = std::fmod(ringAngle + RingRotationSpeed * dt, 360.0f);
    }

    const sf::Color tint = hitFlashTime > 0.0f
        ? sf::Color(255, 175, 175)
        : sf::Color::White;
    bodySprite.setColor(tint);
    ringSprite.setColor(tint);
    updateSpriteTransforms();
}

void YinYangEnemy::render(sf::RenderWindow& window) const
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

    for (int i = 0; i < 3; ++i)
    {
        sf::Sprite ringAfterimage = ringSprite;
        ringAfterimage.setRotation(sf::degrees(ringAngle + static_cast<float>(i) * 42.0f));
        ringAfterimage.setColor(i == 0
            ? ringSprite.getColor()
            : sf::Color(255, 255, 255, static_cast<std::uint8_t>(95 - i * 25)));
        window.draw(ringAfterimage, i == 0 ? sf::RenderStates::Default : sf::RenderStates(sf::BlendAdd));
    }
    window.draw(bodySprite);
    window.setView(previousView);
}

bool YinYangEnemy::takeDamage(float damage)
{
    if (!isAttackable()
        || damage <= 0.0f
        || elapsedTime - startDelay < invincibleDuration)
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

void YinYangEnemy::setInvincibleDuration(float duration)
{
    invincibleDuration = std::max(0.0f, duration);
}

bool YinYangEnemy::isActive() const
{
    return active;
}

bool YinYangEnemy::isAttackable() const
{
    if (!active || elapsedTime < startDelay)
    {
        return false;
    }

    if (motionMode == MotionMode::Hovering)
    {
        return true;
    }

    return centerPosition.x >= Constants::PlayAreaLeft - EnemyHitRadius
        && centerPosition.x <= Constants::PlayAreaLeft
            + Constants::PlayAreaWidth
            + EnemyHitRadius;
}

sf::Vector2f YinYangEnemy::position() const
{
    return centerPosition;
}

float YinYangEnemy::hitRadius() const
{
    return EnemyHitRadius;
}

void YinYangEnemy::loadTexture()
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
            bodySprite.setTexture(texture, true);
            ringSprite.setTexture(texture, true);
            return;
        }
    }
}

void YinYangEnemy::updateSpriteTransforms()
{
    bodySprite.setPosition({ centerPosition.x, centerPosition.y + BodyOffsetY });
    ringSprite.setPosition({ centerPosition.x, centerPosition.y + RingOffsetY });
    ringSprite.setRotation(sf::degrees(ringAngle));
}

void YinYangEnemy::updateTextureRects()
{
    const int column = FirstColorColumn + static_cast<int>(colorIndex);
    bodySprite.setTextureRect(sf::IntRect(
        { column * FrameSize, BodyRow * FrameSize },
        { FrameSize, FrameSize }));
    ringSprite.setTextureRect(sf::IntRect(
        { column * FrameSize, RingRow * FrameSize },
        { FrameSize, FrameSize }));
}
