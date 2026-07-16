#include "BossEnemy.h"

#include "../core/Constants.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>

namespace
{
    constexpr int FrameSize = 96;
    constexpr int FrameCount = 5;
    constexpr float BossScale = 1.92f;
    constexpr float MagicScale = 1.06f;
    constexpr float AnimationFrameDuration = 0.13f;
    constexpr float MoveInterval = 4.0f;
    constexpr float ReflectLaserMoveInterval = 2.0f;
    constexpr float MoveDuration = 1.35f;
    constexpr float ReflectLaserMoveDuration = 2.0f;
    constexpr float HitRadius = 38.0f;
    constexpr float EntranceDuration = 1.75f;
    constexpr float PhaseMoveDuration = 0.9f;
    constexpr float DefaultMaxHealth = 4000.0f;
    constexpr float HealthRingRadius = 100.0f;
    constexpr float HealthRingThickness = 4.0f;
    constexpr int HealthRingSegments = 64;
    constexpr float Pi = 3.14159265358979323846f;

    sf::Vector2f initialPosition()
    {
        return {
            Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f,
            Constants::PlayAreaTop + 155.0f
        };
    }

    float randomFloat(std::mt19937& engine, float minValue, float maxValue)
    {
        std::uniform_real_distribution<float> distribution(minValue, maxValue);
        return distribution(engine);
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

    void appendRingSegment(sf::VertexArray& vertices,
                           sf::Vector2f center,
                           float radius,
                           float thickness,
                           float startRadians,
                           float endRadians,
                           int segmentCount,
                           sf::Color color)
    {
        const float innerRadius = radius - thickness * 0.5f;
        const float outerRadius = radius + thickness * 0.5f;
        const std::size_t baseIndex = vertices.getVertexCount();
        vertices.resize(baseIndex + static_cast<std::size_t>(segmentCount) * 6);

        for (int i = 0; i < segmentCount; ++i)
        {
            const float t0 = static_cast<float>(i) / static_cast<float>(segmentCount);
            const float t1 = static_cast<float>(i + 1) / static_cast<float>(segmentCount);
            const float angle0 = startRadians + (endRadians - startRadians) * t0;
            const float angle1 = startRadians + (endRadians - startRadians) * t1;
            const sf::Vector2f inner0 = center + sf::Vector2f{
                std::cos(angle0) * innerRadius,
                std::sin(angle0) * innerRadius
            };
            const sf::Vector2f outer0 = center + sf::Vector2f{
                std::cos(angle0) * outerRadius,
                std::sin(angle0) * outerRadius
            };
            const sf::Vector2f inner1 = center + sf::Vector2f{
                std::cos(angle1) * innerRadius,
                std::sin(angle1) * innerRadius
            };
            const sf::Vector2f outer1 = center + sf::Vector2f{
                std::cos(angle1) * outerRadius,
                std::sin(angle1) * outerRadius
            };
            const std::size_t vertexIndex = baseIndex + static_cast<std::size_t>(i) * 6;

            vertices[vertexIndex] = sf::Vertex{ inner0, color };
            vertices[vertexIndex + 1] = sf::Vertex{ outer0, color };
            vertices[vertexIndex + 2] = sf::Vertex{ inner1, color };
            vertices[vertexIndex + 3] = sf::Vertex{ inner1, color };
            vertices[vertexIndex + 4] = sf::Vertex{ outer0, color };
            vertices[vertexIndex + 5] = sf::Vertex{ outer1, color };
        }
    }
}

BossEnemy::BossEnemy()
    : bossTexture()
    , magicSquareTexture()
    , bossSprite(bossTexture)
    , magicSquareSprite(magicSquareTexture)
    , hasBossTexture(false)
    , hasMagicSquareTexture(false)
    , basePosition({ initialPosition().x, Constants::PlayAreaTop - 120.0f })
    , moveStartPosition(basePosition)
    , moveTargetPosition(initialPosition())
    , animationTime(0.0f)
    , movementTime(MoveDuration)
    , movementDuration(MoveDuration)
    , retargetTimer(0.0f)
    , magicRotation(0.0f)
    , entranceTime(0.0f)
    , phaseTime(0.0f)
    , phaseMoveTime(PhaseMoveDuration)
    , phaseMoveStartPosition(basePosition)
    , phasePositionOffset(0.0f, 0.0f)
    , health(DefaultMaxHealth)
    , maxHealth(DefaultMaxHealth)
    , invincibleTime(0.0f)
    , motionMode(MotionMode::NonSpellHorizontal)
    , healthRingMode(HealthRingMode::NormalSegment)
    , defeated(false)
    , moveTriggered(false)
    , animationFrame(0)
    , randomEngine(std::random_device{}())
{
    loadTextures();

    bossSprite.setOrigin({ FrameSize * 0.5f, FrameSize * 0.5f });
    bossSprite.setScale({ BossScale, BossScale });
    bossSprite.setPosition(basePosition);
    updateFrame();

    magicSquareSprite.setOrigin({ 128.0f, 128.0f });
    magicSquareSprite.setScale({ MagicScale, MagicScale * 0.72f });
    magicSquareSprite.setColor(sf::Color(170, 220, 255, 112));
    magicSquareSprite.setPosition(basePosition + sf::Vector2f{ 0.0f, 32.0f });
}

void BossEnemy::update(float dt)
{
    if (defeated)
    {
        return;
    }

    animationTime += dt;
    phaseTime += dt;
    invincibleTime = std::max(0.0f, invincibleTime - dt);
    entranceTime = std::min(EntranceDuration, entranceTime + dt);

    if (!isPresent())
    {
        const float progress = smoothStep(entranceTime / EntranceDuration);
        basePosition = moveStartPosition
            + (moveTargetPosition - moveStartPosition) * progress;
        const sf::Vector2f displayPosition = basePosition
            + sf::Vector2f{ 0.0f, std::sin(animationTime * 5.0f) * 1.4f };

        updateFrame();
        bossSprite.setPosition(displayPosition);
        bossSprite.setRotation(sf::degrees(0.0f));
        magicRotation += 7.0f * dt;
        magicSquareSprite.setPosition(displayPosition + sf::Vector2f{ 0.0f, 32.0f });
        magicSquareSprite.setRotation(sf::degrees(magicRotation));
        return;
    }

    if (motionMode == MotionMode::NonSpellHorizontal
        || motionMode == MotionMode::NonSpellWideHorizontal)
    {
        const float interval = motionMode == MotionMode::ReflectLaser
            ? ReflectLaserMoveInterval
            : MoveInterval;
        retargetTimer += dt;
        movementTime = std::min(movementDuration, movementTime + dt);
        if (retargetTimer >= interval && movementTime >= movementDuration)
        {
            chooseNextTarget();
        }
    }
    else if (motionMode == MotionMode::ReflectLaser)
    {
        movementTime = std::min(movementDuration, movementTime + dt);
    }

    const sf::Vector2f targetPosition = targetPositionForMotion();
    if (phaseMoveTime < PhaseMoveDuration)
    {
        phaseMoveTime = std::min(PhaseMoveDuration, phaseMoveTime + dt);
        const float progress = smoothStep(phaseMoveTime / PhaseMoveDuration);
        basePosition = phaseMoveStartPosition
            + (targetPosition - phaseMoveStartPosition) * progress;
    }
    else
    {
        basePosition = targetPosition;
    }

    const bool moving = motionMode != MotionMode::Static;
    magicRotation += 7.0f * dt;

    const float wobbleStrength = moving ? 1.0f : 0.0f;
    const float wobbleX = std::sin(animationTime * 2.0f) * 3.5f * wobbleStrength;
    const float wobbleY = std::sin(animationTime * 3.1f) * 2.2f * wobbleStrength;
    const sf::Vector2f displayPosition = basePosition + sf::Vector2f{ wobbleX, wobbleY };

    updateFrame();
    bossSprite.setPosition(displayPosition);
    bossSprite.setRotation(sf::degrees(std::sin(animationTime * 1.45f) * 2.0f * wobbleStrength));
    bossSprite.setColor(sf::Color::White);

    magicSquareSprite.setPosition(displayPosition + sf::Vector2f{ 0.0f, 32.0f });
    magicSquareSprite.setScale({
        MagicScale,
        MagicScale * 0.72f
    });
    magicSquareSprite.setRotation(sf::degrees(magicRotation));
}

void BossEnemy::render(sf::RenderWindow& window) const
{
    if (defeated)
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

    if (hasMagicSquareTexture)
    {
        window.draw(magicSquareSprite);
    }
    if (hasBossTexture)
    {
        window.draw(bossSprite);
    }
    renderHealthRing(window);

    window.setView(previousView);
}

bool BossEnemy::takeDamage(float damage)
{
    if (!isAttackable() || damage <= 0.0f)
    {
        return false;
    }

    health = std::max(0.0f, health - damage);

    if (health <= 0.0f)
    {
        defeated = true;
        return true;
    }

    return false;
}

void BossEnemy::beginPhase(float newMaxHealth,
                           float invincibleDuration,
                           MotionMode newMotionMode,
                           HealthRingMode newHealthRingMode)
{
    maxHealth = std::max(1.0f, newMaxHealth);
    health = maxHealth;
    invincibleTime = std::max(0.0f, invincibleDuration);
    phaseTime = 0.0f;
    motionMode = newMotionMode;
    healthRingMode = newHealthRingMode;
    movementDuration = motionMode == MotionMode::ReflectLaser
        ? ReflectLaserMoveDuration
        : MoveDuration;
    const bool present = isPresent();
    phaseMoveStartPosition = present ? bossSprite.getPosition() : basePosition;
    phaseMoveTime = present ? 0.0f : PhaseMoveDuration;
    retargetTimer = motionMode == MotionMode::ReflectLaser
        ? ReflectLaserMoveInterval
        : 0.0f;
    movementTime = movementDuration;
    if (present)
    {
        moveStartPosition = phaseMoveStartPosition;
        moveTargetPosition = initialPosition();
    }
    defeated = false;
    moveTriggered = false;
}

bool BossEnemy::isPresent() const
{
    return entranceTime >= EntranceDuration;
}

void BossEnemy::setPhasePositionOffset(sf::Vector2f offset)
{
    phasePositionOffset = offset;
}

void BossEnemy::triggerReflectLaserMove()
{
    if (motionMode == MotionMode::ReflectLaser && isPresent())
    {
        chooseNextTarget();
    }
}

bool BossEnemy::consumeMoveTriggered()
{
    const bool result = moveTriggered;
    moveTriggered = false;
    return result;
}

bool BossEnemy::isAttackable() const
{
    return isPresent() && !defeated && invincibleTime <= 0.0f;
}

bool BossEnemy::isAlive() const
{
    return !defeated;
}

sf::Vector2f BossEnemy::position() const
{
    return bossSprite.getPosition();
}

float BossEnemy::hitRadius() const
{
    return isPresent() && !defeated ? HitRadius : 0.0f;
}

float BossEnemy::healthRatio() const
{
    return std::clamp(health / maxHealth, 0.0f, 1.0f);
}

void BossEnemy::loadTextures()
{
    const std::array<std::filesystem::path, 3> bossCandidates = {
        "assets/stgenm/stage06/enm6.png",
        "Emu/assets/stgenm/stage06/enm6.png",
        "../../Emu/assets/stgenm/stage06/enm6.png"
    };
    const std::array<std::filesystem::path, 3> magicCandidates = {
        "assets/effect/eff_magicsquare.png",
        "Emu/assets/effect/eff_magicsquare.png",
        "../../Emu/assets/effect/eff_magicsquare.png"
    };

    hasBossTexture = loadFirstExisting(bossTexture, bossCandidates);
    hasMagicSquareTexture = loadFirstExisting(magicSquareTexture, magicCandidates);

    if (hasBossTexture)
    {
        bossSprite.setTexture(bossTexture, true);
    }
    if (hasMagicSquareTexture)
    {
        magicSquareSprite.setTexture(magicSquareTexture, true);
    }
}

void BossEnemy::chooseNextTarget()
{
    retargetTimer = 0.0f;
    movementTime = 0.0f;
    moveStartPosition = basePosition;
    moveTriggered = true;

    const sf::Vector2f anchor = initialPosition() + phasePositionOffset;
    const bool reflectLaser = motionMode == MotionMode::ReflectLaser;
    if (reflectLaser)
    {
        constexpr float SafeLeft = Constants::PlayAreaLeft + 150.0f;
        constexpr float SafeRight = Constants::PlayAreaLeft + Constants::PlayAreaWidth - 150.0f;
        constexpr float SafeTop = Constants::PlayAreaTop + 125.0f;
        constexpr float SafeBottom = Constants::PlayAreaTop + 275.0f;
        float xDirection = randomFloat(randomEngine, 0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f;
        float yDirection = randomFloat(randomEngine, 0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f;
        if (basePosition.x + xDirection * 220.0f < SafeLeft
            || basePosition.x + xDirection * 220.0f > SafeRight)
        {
            xDirection = -xDirection;
        }
        if (basePosition.y + yDirection * 58.0f < SafeTop
            || basePosition.y + yDirection * 58.0f > SafeBottom)
        {
            yDirection = -yDirection;
        }
        moveTargetPosition = {
            std::clamp(
                basePosition.x + xDirection * 220.0f,
                SafeLeft,
                SafeRight),
            std::clamp(
                basePosition.y + yDirection * 58.0f,
                SafeTop,
                SafeBottom)
        };
        return;
    }

    const bool wideHorizontal = motionMode == MotionMode::NonSpellWideHorizontal;
    const float targetX = std::clamp(
        anchor.x + randomFloat(
            randomEngine,
            wideHorizontal ? -168.0f : -92.0f,
            wideHorizontal ? 168.0f : 92.0f),
        Constants::PlayAreaLeft + (wideHorizontal ? 118.0f : 230.0f),
        Constants::PlayAreaLeft + Constants::PlayAreaWidth - (wideHorizontal ? 118.0f : 230.0f));
    const float targetY = std::clamp(
        anchor.y + randomFloat(randomEngine, -18.0f, 18.0f),
        Constants::PlayAreaTop + 105.0f,
        Constants::PlayAreaTop + 230.0f);
    moveTargetPosition = { targetX, targetY };
}

void BossEnemy::updateFrame()
{
    animationFrame = static_cast<int>(animationTime / AnimationFrameDuration) % FrameCount;
    bossSprite.setTextureRect(sf::IntRect(
        { animationFrame * FrameSize, 0 },
        { FrameSize, FrameSize }));
}

void BossEnemy::renderHealthRing(sf::RenderWindow& window) const
{
    if (!isPresent() || defeated)
    {
        return;
    }

    const float healthRatio = std::clamp(health / maxHealth, 0.0f, 1.0f);
    const sf::Vector2f center = bossSprite.getPosition();
    const float segmentStart = healthRingMode == HealthRingMode::SpellSegment
        ? Pi
        : -Pi * 0.5f;
    const float segmentLength = healthRingMode == HealthRingMode::NormalSegment
        ? Pi * 1.5f
        : healthRingMode == HealthRingMode::SpellSegment
            ? Pi * 0.5f
            : Pi * 2.0f;

    sf::VertexArray backRing(sf::PrimitiveType::Triangles);
    appendRingSegment(
        backRing,
        center,
        HealthRingRadius,
        2.0f,
        -Pi * 0.5f,
        Pi * 1.5f,
        HealthRingSegments,
        sf::Color(160, 32, 48, 150));
    window.draw(backRing, sf::BlendAdd);

    sf::VertexArray healthRing(sf::PrimitiveType::Triangles);
    appendRingSegment(
        healthRing,
        center,
        HealthRingRadius,
        HealthRingThickness,
        segmentStart + segmentLength * (1.0f - healthRatio),
        segmentStart + segmentLength,
        std::max(1, static_cast<int>(HealthRingSegments * (segmentLength / (Pi * 2.0f)) * healthRatio)),
        sf::Color(255, 245, 250, 245));
    window.draw(healthRing);

    if (healthRingMode == HealthRingMode::NormalSegment)
    {
        sf::VertexArray spellPreview(sf::PrimitiveType::Triangles);
        appendRingSegment(
            spellPreview,
            center,
            HealthRingRadius,
            HealthRingThickness,
            Pi,
            Pi * 1.5f,
            std::max(1, HealthRingSegments / 4),
            sf::Color(255, 245, 250, 245));
        window.draw(spellPreview);
    }

    if (healthRingMode == HealthRingMode::FullRing)
    {
        constexpr std::array<float, 4> lastSpellBreaks = { 0.20f, 0.45f, 0.70f, 0.95f };
        for (const float breakPoint : lastSpellBreaks)
        {
            const float angle = -Pi * 0.5f + Pi * 2.0f * breakPoint;
            const sf::Vector2f markPosition = center + sf::Vector2f{
                std::cos(angle) * HealthRingRadius,
                std::sin(angle) * HealthRingRadius
            };
            const float tangentDegrees = angle * 180.0f / Pi + 90.0f;

            sf::RectangleShape breakMark({ 13.0f, 5.0f });
            breakMark.setOrigin({ 6.5f, 2.5f });
            breakMark.setPosition(markPosition);
            breakMark.setRotation(sf::degrees(tangentDegrees));
            breakMark.setFillColor(sf::Color(70, 96, 255, 245));
            window.draw(breakMark);

            sf::RectangleShape breakGlow({ 19.0f, 8.0f });
            breakGlow.setOrigin({ 9.5f, 4.0f });
            breakGlow.setPosition(markPosition);
            breakGlow.setRotation(sf::degrees(tangentDegrees));
            breakGlow.setFillColor(sf::Color(70, 120, 255, 95));
            window.draw(breakGlow, sf::BlendAdd);
        }
        return;
    }

    sf::RectangleShape breakMark({ 12.0f, 5.0f });
    breakMark.setOrigin({ 6.0f, 2.5f });
    breakMark.setPosition(center + sf::Vector2f{ -HealthRingRadius, 0.0f });
    breakMark.setRotation(sf::degrees(0.0f));
    breakMark.setFillColor(sf::Color(70, 96, 255, 245));
    window.draw(breakMark);

    sf::RectangleShape breakGlow({ 18.0f, 8.0f });
    breakGlow.setOrigin({ 9.0f, 4.0f });
    breakGlow.setPosition(center + sf::Vector2f{ -HealthRingRadius, 0.0f });
    breakGlow.setRotation(sf::degrees(0.0f));
    breakGlow.setFillColor(sf::Color(70, 120, 255, 95));
    window.draw(breakGlow, sf::BlendAdd);
}

sf::Vector2f BossEnemy::targetPositionForMotion() const
{
    const sf::Vector2f anchor = initialPosition() + phasePositionOffset;
    if (motionMode == MotionMode::NonSpellHorizontal
        || motionMode == MotionMode::NonSpellWideHorizontal
        || motionMode == MotionMode::ReflectLaser)
    {
        const float progress = movementDuration > 0.0f
            ? smoothStep(movementTime / movementDuration)
            : 1.0f;
        return moveStartPosition + (moveTargetPosition - moveStartPosition) * progress;
    }

    if (motionMode == MotionMode::Orbit)
    {
        const float angle = phaseTime * 0.62f;
        return {
            anchor.x + std::cos(angle) * 54.0f,
            anchor.y + std::sin(angle) * 24.0f
        };
    }

    if (motionMode == MotionMode::PressRise)
    {
        constexpr float CycleDuration = 5.8f;
        constexpr float PressDuration = 1.45f;
        const float cycleTime = std::fmod(phaseTime, CycleDuration);
        const float lowerY = Constants::PlayAreaTop + Constants::PlayAreaHeight * 0.46f;

        if (cycleTime < PressDuration)
        {
            const float progress = smoothStep(cycleTime / PressDuration);
            return {
                anchor.x,
                anchor.y + (lowerY - anchor.y) * progress
            };
        }

        const float riseProgress = smoothStep(
            (cycleTime - PressDuration) / (CycleDuration - PressDuration));
        return {
            anchor.x,
            lowerY + (anchor.y - lowerY) * riseProgress
        };
    }

    if (motionMode == MotionMode::TriangleLoop)
    {
        constexpr float MoveDuration = 2.75f;
        constexpr float WaitDuration = 1.5f;
        constexpr float LegDuration = MoveDuration + WaitDuration;
        const float totalDuration = LegDuration * 3.0f;
        const float motionTime = std::max(0.0f, phaseTime - EntranceDuration);
        const float loopTime = std::fmod(motionTime, totalDuration);
        const int legIndex = std::min(2, static_cast<int>(loopTime / LegDuration));
        const float legTime = loopTime - static_cast<float>(legIndex) * LegDuration;
        const float progress = legTime < MoveDuration
            ? smoothStep(legTime / MoveDuration)
            : 1.0f;
        const std::array<sf::Vector2f, 3> points = {
            sf::Vector2f{
                Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f,
                Constants::PlayAreaTop + 145.0f
            },
            sf::Vector2f{
                Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.70f,
                Constants::PlayAreaTop + Constants::PlayAreaHeight * 0.46f
            },
            sf::Vector2f{
                Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.30f,
                Constants::PlayAreaTop + Constants::PlayAreaHeight * 0.46f
            }
        };
        const sf::Vector2f start = points[static_cast<std::size_t>(legIndex)];
        const sf::Vector2f end = points[static_cast<std::size_t>((legIndex + 1) % 3)];
        return start + (end - start) * progress + phasePositionOffset;
    }

    return anchor;
}

float BossEnemy::smoothStep(float value)
{
    const float t = std::clamp(value, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
