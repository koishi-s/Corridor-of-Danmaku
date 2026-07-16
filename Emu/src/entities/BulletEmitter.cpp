#include "BulletEmitter.h"

#include "../core/Constants.h"
#include "../util/Collision.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <utility>

namespace
{
    constexpr float Pi = 3.14159265358979323846f;
    constexpr float MinimumFireInterval = 0.01f;
}

BulletEmitter::BulletEmitter()
    : BulletEmitter(BulletEmitterConfig{})
{
}

BulletEmitter::BulletEmitter(const BulletEmitterConfig& config)
    : positionProvider()
    , emitterConfig(config)
    , activeBullets()
    , fireTimer(0.0f)
    , firedCount(0)
    , enabled(true)
{
    setConfig(config);
}

void BulletEmitter::bindTo(PositionProvider provider)
{
    // 回调允许发弹源绑定妖精、Boss 或其他会移动的对象，不依赖具体敌人类型。
    positionProvider = std::move(provider);
}

void BulletEmitter::setConfig(const BulletEmitterConfig& config)
{
    emitterConfig = config;
    emitterConfig.bulletCount = std::max<std::size_t>(1, emitterConfig.bulletCount);
    emitterConfig.fireInterval = std::max(MinimumFireInterval, emitterConfig.fireInterval);
    emitterConfig.bulletSpeed = std::max(0.0f, emitterConfig.bulletSpeed);
    emitterConfig.bulletDeceleration = std::max(0.0f, emitterConfig.bulletDeceleration);
    emitterConfig.bulletSpeedFloor = std::max(0.0f, emitterConfig.bulletSpeedFloor);
    emitterConfig.visualScale = std::max(0.01f, emitterConfig.visualScale);
    firedCount = 0;

    // 配置完成后让下一次更新立即发射，便于敌人登场时及时出弹。
    fireTimer = emitterConfig.fireInterval;
}

void BulletEmitter::setDirectionDegrees(float degrees)
{
    // 道中旋转弹源只需要改变当前朝向，不能重置发弹计时器。
    emitterConfig.directionDegrees = degrees;
}

void BulletEmitter::setAngleStepDegrees(float degrees)
{
    emitterConfig.angleStepDegrees = degrees;
}

void BulletEmitter::setSourceOffset(sf::Vector2f offset)
{
    emitterConfig.sourceOffset = offset;
}

const BulletEmitterConfig& BulletEmitter::config() const
{
    return emitterConfig;
}

void BulletEmitter::setEnabled(bool value)
{
    enabled = value;
}

bool BulletEmitter::isEnabled() const
{
    return enabled;
}

bool BulletEmitter::isBound() const
{
    return static_cast<bool>(positionProvider);
}

void BulletEmitter::update(float dt, sf::Vector2f targetPosition)
{
    struct ReflectionSpawn
    {
        BulletType type;
        std::size_t colorIndex;
        sf::Vector2f position;
        sf::Vector2f velocity;
        int bounceCount;
    };

    std::vector<ReflectionSpawn> reflectionSpawns;
    for (auto& bullet : activeBullets)
    {
        bullet.update(dt);
        sf::Vector2f reflectionPosition;
        sf::Vector2f reflectionVelocity;
        int reflectionBounceCount = 0;
        if (bullet.consumeReflectionSpawn(
                reflectionPosition,
                reflectionVelocity,
                reflectionBounceCount))
        {
            reflectionSpawns.push_back({
                bullet.bulletType(),
                bullet.colorIndex(),
                reflectionPosition,
                reflectionVelocity,
                reflectionBounceCount
            });
        }
    }

    for (const auto& spawn : reflectionSpawns)
    {
        activeBullets.emplace_back(
            spawn.type,
            spawn.colorIndex,
            spawn.position,
            spawn.velocity,
            emitterConfig.visualScale,
            emitterConfig.alignBulletToVelocity);
        activeBullets.back().setPlayAreaBounceCount(spawn.bounceCount);
    }

    activeBullets.erase(
        std::remove_if(activeBullets.begin(), activeBullets.end(),
            [](const Bullet& bullet)
            {
                return !bullet.isActive();
            }),
        activeBullets.end());

    if (!enabled
        || !isBound()
        || (emitterConfig.maxFireCount > 0 && firedCount >= emitterConfig.maxFireCount))
    {
        return;
    }

    fireTimer += dt;
    while (fireTimer >= emitterConfig.fireInterval
           && (emitterConfig.maxFireCount == 0 || firedCount < emitterConfig.maxFireCount))
    {
        fireTimer -= emitterConfig.fireInterval;
        fireAt(targetPosition);
    }
}

void BulletEmitter::render(sf::RenderWindow& window) const
{
    if (activeBullets.empty())
    {
        return;
    }

    const sf::View previousView = window.getView();
    sf::View clippedView = previousView;
    const sf::FloatRect viewport = previousView.getViewport();

    // 敌弹严格裁剪在战斗区内，避免飞入右侧信息栏或窗口边缘。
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

    for (const auto& bullet : activeBullets)
    {
        bullet.render(window);
    }

    window.setView(previousView);
}

void BulletEmitter::fireAt(sf::Vector2f targetPosition)
{
    if (!enabled
        || !isBound()
        || (emitterConfig.maxFireCount > 0 && firedCount >= emitterConfig.maxFireCount))
    {
        return;
    }

    const sf::Vector2f source = sourcePosition();
    float centerDirection = firingDirection(source, targetPosition);
    static std::mt19937 engine(std::random_device{}());
    if (emitterConfig.randomizeDirection)
    {
        const float spread = std::max(0.0f, emitterConfig.randomDirectionSpreadDegrees);
        std::uniform_real_distribution<float> distribution(-spread * 0.5f, spread * 0.5f);
        centerDirection += distribution(engine);
    }
    const float centerIndex = (static_cast<float>(emitterConfig.bulletCount) - 1.0f) * 0.5f;

    for (std::size_t i = 0; i < emitterConfig.bulletCount; ++i)
    {
        // 偶数弹数时 centerIndex 为半整数，瞄准线自然位于中间两颗子弹之间。
        const float angleOffset = (static_cast<float>(i) - centerIndex)
                                * emitterConfig.angleStepDegrees;
        float bulletAngle = centerDirection + angleOffset;
        float localAngle = angleOffset;
        if (emitterConfig.randomBulletJitterDegrees > 0.0f)
        {
            std::uniform_real_distribution<float> distribution(0.0f, 1.0f);
            const float triangular = distribution(engine) + distribution(engine) - 1.0f;
            const float jitter = triangular * emitterConfig.randomBulletJitterDegrees;
            bulletAngle += jitter;
            localAngle += jitter;
        }
        const float bulletSpeed = std::max(
            0.0f,
            emitterConfig.bulletSpeed + emitterConfig.bulletSpeedStep * static_cast<float>(i));
        sf::Vector2f bulletVelocity = velocityFromAngle(bulletAngle, bulletSpeed);
        if (emitterConfig.bulletVelocityScale.x != 1.0f
            || emitterConfig.bulletVelocityScale.y != 1.0f)
        {
            if (emitterConfig.rotateVelocityScaleWithDirection)
            {
                const sf::Vector2f localVelocity = velocityFromAngle(localAngle, bulletSpeed);
                const sf::Vector2f scaledVelocity = {
                    localVelocity.x * emitterConfig.bulletVelocityScale.x,
                    localVelocity.y * emitterConfig.bulletVelocityScale.y
                };
                const float rotation = centerDirection * Pi / 180.0f;
                const float cosine = std::cos(rotation);
                const float sine = std::sin(rotation);
                bulletVelocity = {
                    scaledVelocity.x * cosine - scaledVelocity.y * sine,
                    scaledVelocity.x * sine + scaledVelocity.y * cosine
                };
            }
            else
            {
                bulletVelocity.x *= emitterConfig.bulletVelocityScale.x;
                bulletVelocity.y *= emitterConfig.bulletVelocityScale.y;
            }
        }
        const float radians = bulletAngle * Pi / 180.0f;
        const sf::Vector2f forward = { std::sin(radians), -std::cos(radians) };
        const sf::Vector2f side = { forward.y, -forward.x };
        float sourceIndex = static_cast<float>(i) - centerIndex;
        if ((emitterConfig.bulletSourceStep.x != 0.0f
             || emitterConfig.bulletSourceStep.y != 0.0f)
            && emitterConfig.bulletCount % 2 == 0)
        {
            sourceIndex += sourceIndex < 0.0f ? -0.5f : 0.5f;
        }
        const sf::Vector2f bulletSource = source
            + side * emitterConfig.bulletSourceStep.x * sourceIndex
            + forward * emitterConfig.bulletSourceStep.y * sourceIndex;
        std::size_t colorIndex = emitterConfig.colorIndex;
        if (emitterConfig.randomizeColor)
        {
            const std::size_t colorCount = std::max<std::size_t>(
                1,
                Bullet::availableColorCount(emitterConfig.type));
            const std::size_t randomColorCount = emitterConfig.randomColorCount > 0
                ? std::min(emitterConfig.randomColorCount, colorCount)
                : colorCount;
            std::uniform_int_distribution<std::size_t> colorDistribution(0, randomColorCount - 1);
            colorIndex = (emitterConfig.colorIndex + colorDistribution(engine)) % colorCount;
        }
        else if (emitterConfig.alternateColor && i % 2 == 1)
        {
            colorIndex = emitterConfig.alternateColorIndex
                % std::max<std::size_t>(1, Bullet::availableColorCount(emitterConfig.type));
        }
        activeBullets.emplace_back(
            emitterConfig.type,
            colorIndex,
            bulletSource,
            bulletVelocity,
            emitterConfig.visualScale,
            emitterConfig.alignBulletToVelocity);

        if (emitterConfig.bulletDeceleration > 0.0f && bulletSpeed > 0.0f)
        {
            activeBullets.back().setAcceleration(
                -bulletVelocity / bulletSpeed * emitterConfig.bulletDeceleration);
            activeBullets.back().setSpeedFloor(emitterConfig.bulletSpeedFloor);
        }
        else if (emitterConfig.bulletAcceleration.x != 0.0f
                 || emitterConfig.bulletAcceleration.y != 0.0f)
        {
            activeBullets.back().setAcceleration(emitterConfig.bulletAcceleration);
        }
        activeBullets.back().setPlayAreaBounceCount(emitterConfig.bulletBounceCount);
    }

    ++firedCount;
    if (emitterConfig.oscillateDirectionStep)
    {
        emitterConfig.directionDegrees += firedCount % 2 == 1
            ? emitterConfig.directionStepPerFireDegrees
            : -emitterConfig.directionStepPerFireDegrees;
    }
    else
    {
        emitterConfig.directionDegrees += emitterConfig.directionStepPerFireDegrees;
    }
}

void BulletEmitter::clearBullets()
{
    activeBullets.clear();
}

std::vector<sf::Vector2f> BulletEmitter::destroyBulletsInPlayArea()
{
    const sf::FloatRect playBounds(
        { Constants::PlayAreaLeft, Constants::PlayAreaTop },
        { Constants::PlayAreaWidth, Constants::PlayAreaHeight });
    std::vector<sf::Vector2f> destroyedPositions;
    destroyedPositions.reserve(activeBullets.size());

    for (const auto& bullet : activeBullets)
    {
        if (bullet.isActive() && playBounds.contains(bullet.position()))
        {
            destroyedPositions.push_back(bullet.position());
        }
    }

    // 场外缓存弹也一并清理，但只有场内弹的位置会用于生成绿点。
    activeBullets.clear();
    return destroyedPositions;
}

std::vector<sf::Vector2f> BulletEmitter::destroyBulletsInPlayAreaIf(
    const std::function<bool(sf::Vector2f, float)>& predicate)
{
    const sf::FloatRect playBounds(
        { Constants::PlayAreaLeft, Constants::PlayAreaTop },
        { Constants::PlayAreaWidth, Constants::PlayAreaHeight });
    std::vector<sf::Vector2f> destroyedPositions;

    for (auto& bullet : activeBullets)
    {
        if (!bullet.isActive() || !playBounds.contains(bullet.position()))
        {
            continue;
        }

        if (predicate(bullet.position(), bullet.collisionRadius()))
        {
            destroyedPositions.push_back(bullet.position());
            bullet.deactivate();
        }
    }

    activeBullets.erase(
        std::remove_if(activeBullets.begin(), activeBullets.end(),
            [](const Bullet& bullet)
            {
                return !bullet.isActive();
            }),
        activeBullets.end());

    return destroyedPositions;
}

bool BulletEmitter::collidesWithCircle(sf::Vector2f center, float radius) const
{
    return std::any_of(activeBullets.begin(), activeBullets.end(),
        [center, radius](const Bullet& bullet)
        {
            return bullet.isActive()
                && bullet.collidesWithCircle(center, radius);
        });
}

std::uint32_t BulletEmitter::updateGraze(sf::Vector2f center, float radius, float grazeMargin)
{
    std::uint32_t grazeHits = 0;

    for (auto& bullet : activeBullets)
    {
        if (bullet.updateGraze(center, radius, grazeMargin))
        {
            ++grazeHits;
        }
    }

    return grazeHits;
}

std::size_t BulletEmitter::activeBulletCount() const
{
    return activeBullets.size();
}

const std::vector<Bullet>& BulletEmitter::bullets() const
{
    return activeBullets;
}

sf::Vector2f BulletEmitter::sourcePosition() const
{
    if (!positionProvider)
    {
        return emitterConfig.sourceOffset;
    }

    return positionProvider() + emitterConfig.sourceOffset;
}

float BulletEmitter::firingDirection(sf::Vector2f source, sf::Vector2f target) const
{
    if (!emitterConfig.aimAtTarget)
    {
        return emitterConfig.directionDegrees;
    }

    const sf::Vector2f difference = target - source;
    const float aimedAngle = std::atan2(difference.x, -difference.y) * 180.0f / Pi;
    return aimedAngle + emitterConfig.directionDegrees;
}

sf::Vector2f BulletEmitter::velocityFromAngle(float degrees, float speed)
{
    const float radians = degrees * Pi / 180.0f;
    return { std::sin(radians) * speed, -std::cos(radians) * speed };
}
