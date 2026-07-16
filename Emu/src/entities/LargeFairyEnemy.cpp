#include "LargeFairyEnemy.h"

#include "../core/Constants.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>

namespace
{
    constexpr int FrameSize = 64;
    constexpr float EnemyScale = 1.65f;
    constexpr float MaxHealth = 2000.0f;
    constexpr float EnemyHitRadius = 35.0f;
    constexpr float EnterDuration = 2.15f;
    constexpr float LeaveDuration = 4.2f;
    constexpr float DefaultWaitDuration = 10.0f;
    constexpr float PrepareLeaveDuration = 0.25f;
    constexpr float IdleFrameDuration = 0.14f;
    constexpr float MoveFrameDuration = 0.16f;
    constexpr float HitFlashDuration = 0.07f;
    constexpr float WaitY = Constants::PlayAreaTop + 265.0f;
    constexpr float MovingDamageRate = 0.35f;

    sf::Vector2f startPosition()
    {
        return {
            Constants::PlayAreaLeft - 72.0f,
            WaitY
        };
    }

    sf::Vector2f waitPosition()
    {
        return {
            Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f,
            WaitY
        };
    }

    float leaveRightX()
    {
        return Constants::PlayAreaLeft + Constants::PlayAreaWidth + 84.0f;
    }

    float smoothStep(float value)
    {
        const float t = std::clamp(value, 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    }

    float lerp(float from, float to, float t)
    {
        return from + (to - from) * t;
    }
}

LargeFairyEnemy::LargeFairyEnemy()
    : texture()
    , sprite(texture)
    , hasTexture(false)
    , phase(Phase::Entering)
    , phaseTime(0.0f)
    , animationTime(0.0f)
    , hitFlashTime(0.0f)
    , health(MaxHealth)
    , enterStartPoint(startPosition())
    , waitPoint(waitPosition())
    , leavePoint({ leaveRightX(), WaitY })
    , startDelay(0.0f)
    , waitDuration(DefaultWaitDuration)
    , invincibleDuration(0.0f)
    , animationFrame(0)
{
    loadTexture();
    sprite.setOrigin({ FrameSize * 0.5f, FrameSize * 0.5f });
    sprite.setScale({ EnemyScale, EnemyScale });
    sprite.setPosition(startPosition());
    updateTextureRect();
}

LargeFairyEnemy::LargeFairyEnemy(sf::Vector2f waitPosition, float delay, float duration)
    : texture()
    , sprite(texture)
    , hasTexture(false)
    , phase(Phase::Entering)
    , phaseTime(0.0f)
    , animationTime(0.0f)
    , hitFlashTime(0.0f)
    , health(MaxHealth)
    , enterStartPoint({ waitPosition.x, Constants::PlayAreaTop - 90.0f })
    , waitPoint(waitPosition)
    , leavePoint({ waitPosition.x, Constants::PlayAreaTop - 100.0f })
    , startDelay(std::max(0.0f, delay))
    , waitDuration(std::max(0.1f, duration))
    , invincibleDuration(0.0f)
    , animationFrame(0)
{
    loadTexture();
    sprite.setOrigin({ FrameSize * 0.5f, FrameSize * 0.5f });
    sprite.setScale({ EnemyScale, EnemyScale });
    sprite.setPosition(enterStartPoint);
    updateTextureRect();
}

void LargeFairyEnemy::update(float dt)
{
    if (phase == Phase::Dead)
    {
        return;
    }

    phaseTime += dt;
    hitFlashTime = std::max(0.0f, hitFlashTime - dt);
    updateMovement(dt);
    updateAnimation(dt);

    if (hitFlashTime > 0.0f)
    {
        sprite.setColor(sf::Color(255, 175, 175));
    }
    else
    {
        sprite.setColor(sf::Color::White);
    }
}

void LargeFairyEnemy::render(sf::RenderWindow& window) const
{
    if (hasTexture && phase != Phase::Dead)
    {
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
}

bool LargeFairyEnemy::takeDamage(float damage)
{
    if (!isAttackable()
        || damage <= 0.0f
        || (phase == Phase::Waiting && phaseTime < invincibleDuration))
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

void LargeFairyEnemy::setInvincibleDuration(float duration)
{
    invincibleDuration = std::max(0.0f, duration);
}

bool LargeFairyEnemy::isAlive() const
{
    return phase != Phase::Dead;
}

bool LargeFairyEnemy::isActive() const
{
    return phase != Phase::Dead;
}

bool LargeFairyEnemy::isAttackable() const
{
    // 入场下落阶段作为演出用无敌移动，不受击也不发弹。
    return phase == Phase::Waiting
        || phase == Phase::PreparingToLeave
        || phase == Phase::Leaving;
}

bool LargeFairyEnemy::isFiring() const
{
    return phase == Phase::Waiting;
}

sf::Vector2f LargeFairyEnemy::position() const
{
    return sprite.getPosition();
}

float LargeFairyEnemy::hitRadius() const
{
    return EnemyHitRadius;
}

void LargeFairyEnemy::loadTexture()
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

void LargeFairyEnemy::updateMovement(float dt)
{
    sf::Vector2f current = sprite.getPosition();

    if (phase == Phase::Entering)
    {
        if (phaseTime < startDelay)
        {
            sprite.setPosition(enterStartPoint);
            return;
        }

        const float progress = smoothStep((phaseTime - startDelay) / EnterDuration);
        const sf::Vector2f start = enterStartPoint;
        const sf::Vector2f target = waitPoint;
        current.x = lerp(start.x, target.x, progress);
        // 入场阶段必须从场外上方缓慢降到目标点，不能直接跳到待机高度。
        current.y = lerp(start.y, target.y, progress)
            - std::sin(progress * 3.1415926f) * 14.0f;
        sprite.setPosition(current);

        if (phaseTime >= startDelay + EnterDuration)
        {
            phase = Phase::Waiting;
            phaseTime = 0.0f;
            animationFrame = 0;
            animationTime = 0.0f;
            sprite.setPosition(target);
        }
        return;
    }

    if (phase == Phase::Waiting)
    {
        const sf::Vector2f target = waitPoint;
        sprite.setPosition({
            target.x,
            target.y + std::sin(phaseTime * 2.2f) * 4.0f
        });
    }

    if (phase == Phase::Waiting && phaseTime >= waitDuration)
    {
        phase = Phase::PreparingToLeave;
        phaseTime = 0.0f;
        animationFrame = 0;
        animationTime = 0.0f;
        return;
    }

    if (phase == Phase::PreparingToLeave && phaseTime >= PrepareLeaveDuration)
    {
        phase = Phase::Leaving;
        phaseTime = 0.0f;
        animationFrame = 0;
        animationTime = 0.0f;
        return;
    }

    if (phase == Phase::Leaving)
    {
        const float progress = smoothStep(phaseTime / LeaveDuration);
        const sf::Vector2f start = waitPoint;
        current.x = lerp(start.x, leavePoint.x, progress);
        current.y = start.y - std::sin(progress * 3.1415926f) * 10.0f;
        current.y = lerp(current.y, leavePoint.y, progress);
        sprite.setPosition(current);

        if (phaseTime >= LeaveDuration)
        {
            phase = Phase::Dead;
        }
    }
}

void LargeFairyEnemy::updateAnimation(float dt)
{
    const float frameDuration = phase == Phase::Waiting
        ? IdleFrameDuration
        : MoveFrameDuration;
    const int frameCount = phase == Phase::Waiting ? 4
                         : phase == Phase::PreparingToLeave ? 1
                                                            : 2;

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

void LargeFairyEnemy::updateTextureRect()
{
    sf::IntRect rect({ 0, 0 }, { FrameSize, FrameSize });

    if (phase == Phase::Waiting)
    {
        // 最后一行前四张作为原地待机动作。
        rect.position = { animationFrame * FrameSize, 7 * FrameSize };
    }
    else if (phase == Phase::PreparingToLeave)
    {
        // 最后一行第五张作为从待机切换到移动前的过渡姿势。
        rect.position = { 4 * FrameSize, 7 * FrameSize };
    }
    else
    {
        // 移动时只使用右下角较稳定的两帧，避免六帧强行循环造成抽动。
        const int frame = animationFrame % 2;
        rect.position = { (6 + frame) * FrameSize, 6 * FrameSize };
    }

    sprite.setTextureRect(rect);
}
