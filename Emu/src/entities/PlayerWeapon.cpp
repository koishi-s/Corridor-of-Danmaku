#include "PlayerWeapon.h"

#include "../core/Constants.h"
#include "../core/InputManager.h"
#include "../core/SoundManager.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>

namespace
{
    constexpr float MainShotInterval = 0.033f;
    constexpr float OptionShotInterval = 0.09f;
    constexpr float MainShotSpeed = 2100.0f;
    constexpr float OptionShotSpeed = 720.0f;
    constexpr float MainShotRadius = 5.0f;
    constexpr float OptionShotRadius = 5.0f;
    constexpr float MainShotDamage = 18.0f;
    constexpr float OptionShotDamage = 15.0f;

    constexpr float OptionFollowSpeed = 14.0f;
    constexpr float OptionOuterScale = 2.4f;
    constexpr float OptionInnerMaximumScale = 1.7f;
    constexpr float OptionInnerPulseDuration = 0.55f;
    constexpr float GlowFrameDuration = 0.06f;
    constexpr float LaserStartupDuration = 0.2f;
    constexpr float LaserScrollSpeed = 700.0f;
    constexpr float MainImpactFrameDuration = 0.08f;
    constexpr float OptionImpactFrameDuration = 0.055f;

    constexpr int AtlasCellSize = 16;
    constexpr int LaserTextureLength = 256;
    constexpr int MainProjectileWidth = 32;
    constexpr int MainProjectileHeight = 16;
    constexpr int ImpactFrameSize = 32;

    float laserOutwardAngle(std::size_t optionIndex)
    {
        return optionIndex == 0 ? -10.0f
             : optionIndex == 3 ? 10.0f
                                : 0.0f;
    }

    sf::Vector2f laserDirection(std::size_t optionIndex)
    {
        const float radians = laserOutwardAngle(optionIndex)
                            * 3.14159265358979323846f / 180.0f;
        return { std::sin(radians), -std::cos(radians) };
    }

    const std::array<sf::Vector2f, 4> HighSpeedOffsets = {
        sf::Vector2f{ -62.0f, -20.0f },
        sf::Vector2f{ -34.0f, -72.0f },
        sf::Vector2f{ 34.0f, -72.0f },
        sf::Vector2f{ 62.0f, -20.0f }
    };

    const std::array<sf::Vector2f, 4> LowSpeedOffsets = {
        sf::Vector2f{ -42.0f, -68.0f },
        sf::Vector2f{ -14.0f, -82.0f },
        sf::Vector2f{ 14.0f, -82.0f },
        sf::Vector2f{ 42.0f, -68.0f }
    };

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

    sf::View playAreaClippedView(const sf::View& view)
    {
        sf::View clippedView = view;
        const sf::FloatRect viewport = view.getViewport();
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
        return clippedView;
    }
}

PlayerWeapon::PlayerWeapon()
    : playerTexture()
    , glowTexture()
    , effectRandom()
    , hasPlayerTexture(false)
    , hasGlowTexture(false)
    , optionPositions{}
    , optionOffsets{}
    , optionsInitialized(false)
    , lowSpeedMode(false)
    , shooting(false)
    , optionsVisible(true)
    , forceOptionsHidden(false)
    , fireSidePairNext(true)
    , mainShotTimer(MainShotInterval)
    , optionShotTimer(OptionShotInterval)
    , innerPulseTime(0.0f)
    , glowAnimationTime(0.0f)
    , laserFlowTime(0.0f)
    , laserExtension(0.0f)
    , hasLaserTarget(false)
    , laserTargetPosition(0.0f, 0.0f)
    , laserTargetRadius(0.0f)
    , laserLengths{}
    , laserHitFlags{}
{
    loadTextures();
}

void PlayerWeapon::update(float dt, const Player& player, bool shootingDisabled)
{
    lowSpeedMode = player.isLowSpeed();
    optionsVisible = !forceOptionsHidden && !player.isWaitingToRespawn();
    // Bomb 持续期间屏蔽 Z 键，主炮、子机弹和激光统一停止发射。
    shooting = !shootingDisabled && InputManager::isKeyDown(sf::Keyboard::Key::Z);

    updateOptions(dt, player);
    updateShooting(dt, player);
    updateProjectiles(dt);
    updateImpactEffects(dt);

    // 高速射击时让激光在 0.2 秒内向前伸展，松开或切换低速后立刻收回。
    if (shooting && !lowSpeedMode)
    {
        SoundManager::play(SoundEffect::Laser, 0.16f);
        laserExtension = std::min(1.0f, laserExtension + dt / LaserStartupDuration);
    }
    else
    {
        laserExtension = 0.0f;
    }

    updateLaserCollisions();
    updateLaserImpactParticles(dt);

    innerPulseTime += dt;
    glowAnimationTime += dt;
    laserFlowTime += dt;
}

void PlayerWeapon::render(sf::RenderWindow& window) const
{
    const sf::View previousView = window.getView();
    window.setView(playAreaClippedView(previousView));

    renderLasers(window);
    renderOptions(window);
    renderProjectiles(window);
    renderImpactEffects(window);

    window.setView(previousView);
}

void PlayerWeapon::renderForeground(sf::RenderWindow& window) const
{
    const sf::View previousView = window.getView();
    window.setView(playAreaClippedView(previousView));

    // 高速射击发光单独放在最后绘制，确保不被子机、自机或弹痕遮挡。
    renderOptionGlows(window);
    renderLaserImpacts(window);

    window.setView(previousView);
}

void PlayerWeapon::setLaserTarget(sf::Vector2f position, float radius)
{
    hasLaserTarget = true;
    laserTargetPosition = position;
    laserTargetRadius = radius;
}

bool PlayerWeapon::isLaserHittingTarget() const
{
    return std::any_of(laserHitFlags.begin(), laserHitFlags.end(),
        [](bool hit)
        {
            return hit;
        });
}

std::size_t PlayerWeapon::projectileCount() const
{
    return projectiles.size();
}

sf::Vector2f PlayerWeapon::projectilePosition(std::size_t index) const
{
    return projectiles.at(index).position;
}

float PlayerWeapon::projectileRadius(std::size_t index) const
{
    return projectiles.at(index).radius;
}

void PlayerWeapon::setForceOptionsHidden(bool hidden)
{
    forceOptionsHidden = hidden;
}

float PlayerWeapon::projectileDamage(std::size_t index) const
{
    const Projectile& projectile = projectiles.at(index);
    return projectile.kind == ProjectileKind::MainCannon
        ? MainShotDamage
        : OptionShotDamage;
}

void PlayerWeapon::registerProjectileHit(std::size_t index)
{
    if (index >= projectiles.size() || !projectiles[index].active)
    {
        return;
    }

    Projectile& projectile = projectiles[index];
    const ImpactKind impactKind = projectile.kind == ProjectileKind::MainCannon
        ? ImpactKind::MainCannon
        : ImpactKind::OptionShot;

    sf::Vector2f impactPosition = projectile.position;

    if (impactKind == ImpactKind::OptionShot)
    {
        // 每颗低速弹只生成一次爆点，但位置在命中点周围做少量随机偏移。
        impactPosition.x += effectRandom.rangeFloat(-18.0f, 18.0f);
        impactPosition.y += effectRandom.rangeFloat(-14.0f, 14.0f);
    }

    spawnImpact(impactPosition, impactKind);
    projectile.active = false;
}

void PlayerWeapon::loadTextures()
{
    const std::array<std::filesystem::path, 3> playerCandidates = {
        "assets/player/pl01/pl01.png",
        "Emu/assets/player/pl01/pl01.png",
        "../../Emu/assets/player/pl01/pl01.png"
    };

    const std::array<std::filesystem::path, 3> glowCandidates = {
        "assets/effect/eff_base.png",
        "Emu/assets/effect/eff_base.png",
        "../../Emu/assets/effect/eff_base.png"
    };

    hasPlayerTexture = loadFirstExisting(playerTexture, playerCandidates);
    hasGlowTexture = loadFirstExisting(glowTexture, glowCandidates);

    if (hasPlayerTexture)
    {
        playerTexture.setSmooth(false);
    }
    if (hasGlowTexture)
    {
        glowTexture.setSmooth(false);
    }
}

void PlayerWeapon::updateOptions(float dt, const Player& player)
{
    const auto& offsets = lowSpeedMode ? LowSpeedOffsets : HighSpeedOffsets;
    const float followAmount = std::min(1.0f, OptionFollowSpeed * dt);

    for (std::size_t i = 0; i < optionPositions.size(); ++i)
    {
        if (!optionsInitialized)
        {
            optionOffsets[i] = offsets[i];
        }
        else
        {
            optionOffsets[i] += (offsets[i] - optionOffsets[i]) * followAmount;
        }

        // 仅让队形偏移发生过渡，世界位置始终直接跟随自机，避免移动时产生拖尾。
        optionPositions[i] = player.position() + optionOffsets[i];
    }

    optionsInitialized = true;
}

void PlayerWeapon::updateShooting(float dt, const Player& player)
{
    if (!shooting)
    {
        // 松开射击键后蓄满计时，使下一次按下能立刻发射。
        mainShotTimer = MainShotInterval;
        optionShotTimer = OptionShotInterval;
        return;
    }

    mainShotTimer += dt;

    while (mainShotTimer >= MainShotInterval)
    {
        mainShotTimer -= MainShotInterval;
        fireMainCannon(player.position());
    }

    if (!lowSpeedMode)
    {
        return;
    }

    optionShotTimer += dt;

    while (optionShotTimer >= OptionShotInterval)
    {
        optionShotTimer -= OptionShotInterval;
        fireOptionPair(fireSidePairNext);
        fireSidePairNext = !fireSidePairNext;
    }
}

void PlayerWeapon::updateProjectiles(float dt)
{
    for (auto& projectile : projectiles)
    {
        if (projectile.active)
        {
            projectile.position += projectile.velocity * dt;
        }
    }

    const float removalTop = Constants::PlayAreaTop - 80.0f;
    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(),
            [removalTop](const Projectile& projectile)
            {
                return !projectile.active || projectile.position.y < removalTop;
            }),
        projectiles.end());
}

void PlayerWeapon::updateImpactEffects(float dt)
{
    for (auto& effect : impactEffects)
    {
        effect.position += effect.velocity * dt;
        effect.frameTime += dt;
        const float frameDuration = effect.kind == ImpactKind::MainCannon
            ? MainImpactFrameDuration
            : OptionImpactFrameDuration;

        while (effect.frameTime >= frameDuration)
        {
            effect.frameTime -= frameDuration;
            ++effect.frame;
        }
    }

    impactEffects.erase(
        std::remove_if(impactEffects.begin(), impactEffects.end(),
            [](const ImpactEffect& effect)
            {
                const int frameCount = effect.kind == ImpactKind::MainCannon ? 3 : 8;
                return effect.frame >= frameCount;
            }),
        impactEffects.end());
}

void PlayerWeapon::updateLaserImpactParticles(float dt)
{
    for (auto& particle : laserImpactParticles)
    {
        particle.age += dt;
        particle.position += particle.velocity * dt;
    }

    laserImpactParticles.erase(
        std::remove_if(laserImpactParticles.begin(), laserImpactParticles.end(),
            [](const LaserImpactParticle& particle)
            {
                return particle.age >= particle.lifetime;
            }),
        laserImpactParticles.end());
}

void PlayerWeapon::updateLaserCollisions()
{
    laserLengths.fill(0.0f);
    laserHitFlags.fill(false);

    if (!shooting || lowSpeedMode || !optionsInitialized)
    {
        return;
    }

    for (std::size_t i = 0; i < optionPositions.size(); ++i)
    {
        const sf::Vector2f direction = laserDirection(i);
        const float distanceToTop = (optionPositions[i].y - Constants::PlayAreaTop)
                                  / -direction.y;
        const float extendedDistance = std::max(0.0f, distanceToTop) * laserExtension;
        laserLengths[i] = extendedDistance;

        if (!hasLaserTarget || extendedDistance <= 20.0f)
        {
            continue;
        }

        const sf::Vector2f difference = optionPositions[i] - laserTargetPosition;
        const float expandedRadius = laserTargetRadius + 10.0f;
        const float projection = difference.x * direction.x + difference.y * direction.y;
        const float constant = difference.x * difference.x + difference.y * difference.y
                             - expandedRadius * expandedRadius;
        const float discriminant = projection * projection - constant;

        if (discriminant < 0.0f)
        {
            continue;
        }

        const float hitDistance = -projection - std::sqrt(discriminant);

        if (hitDistance >= 20.0f && hitDistance <= extendedDistance)
        {
            laserLengths[i] = hitDistance;
            laserHitFlags[i] = true;

            const sf::Vector2f hitPosition = optionPositions[i] + direction * hitDistance;
            const sf::Vector2f backwardVelocity = direction * -180.0f;
            const sf::Vector2f leftwardVelocity{ -80.0f, 0.0f };
            const sf::Vector2f randomOffset{
                effectRandom.rangeFloat(4.0f, 12.0f),
                effectRandom.rangeFloat(-7.0f, 7.0f)
            };

            // 激光按帧造成伤害，因此每个命中帧都生成一枚向左、向发射端散开的特效。
            laserImpactParticles.push_back({
                hitPosition + randomOffset,
                backwardVelocity + leftwardVelocity,
                0.0f,
                0.22f
            });
        }
    }
}

void PlayerWeapon::fireMainCannon(sf::Vector2f playerPosition)
{
    constexpr float columnOffset = 10.0f;
    constexpr float muzzleOffsetY = 34.0f;

    for (const float offsetX : { -columnOffset, columnOffset })
    {
        projectiles.push_back({
            playerPosition + sf::Vector2f{ offsetX, -muzzleOffsetY },
            // 所有主炮弹保持统一高速，避免新弹因速度不同追上旧弹。
            { 0.0f, -MainShotSpeed },
            ProjectileKind::MainCannon,
            MainShotRadius,
            true
        });
    }
}

void PlayerWeapon::fireOptionPair(bool sidePair)
{
    SoundManager::play(SoundEffect::OptionShot, 0.09f);

    const std::array<std::size_t, 2> indices = sidePair
        ? std::array<std::size_t, 2>{ 0, 3 }
        : std::array<std::size_t, 2>{ 1, 2 };

    for (const std::size_t index : indices)
    {
        projectiles.push_back({
            optionPositions[index] + sf::Vector2f{ 0.0f, -16.0f },
            { 0.0f, -OptionShotSpeed },
            ProjectileKind::OptionShot,
            OptionShotRadius,
            true
        });
    }
}

void PlayerWeapon::spawnImpact(sf::Vector2f position, ImpactKind kind)
{
    // 主炮特效短暂沿射击方向前进，低速弹爆炸则停留在随机命中点。
    const sf::Vector2f velocity = kind == ImpactKind::MainCannon
        ? sf::Vector2f{ 0.0f, -160.0f }
        : sf::Vector2f{ 0.0f, 0.0f };
    impactEffects.push_back({ position, velocity, kind, 0, 0.0f });
}

void PlayerWeapon::renderLasers(sf::RenderWindow& window) const
{
    if (!hasPlayerTexture || !shooting || lowSpeedMode)
    {
        return;
    }

    const float movingOffset = std::fmod(
        laserFlowTime * LaserScrollSpeed,
        static_cast<float>(LaserTextureLength));

    for (std::size_t optionIndex = 0; optionIndex < optionPositions.size(); ++optionIndex)
    {
        const sf::Vector2f optionPosition = optionPositions[optionIndex];
        const float outwardAngle = laserOutwardAngle(optionIndex);
        const sf::Vector2f direction = laserDirection(optionIndex);
        const float maximumDistance = laserLengths[optionIndex];
        // 将第六行 256x16 的整条渐变激光首尾衔接，并持续向前滚动。
        for (float tileStart = 20.0f + movingOffset - LaserTextureLength;
             tileStart < maximumDistance;
             tileStart += LaserTextureLength)
        {
            const float visibleStart = std::max(20.0f, tileStart);
            const float visibleEnd = std::min(maximumDistance, tileStart + LaserTextureLength);

            if (visibleEnd <= visibleStart)
            {
                continue;
            }

            const int textureLeft = static_cast<int>(visibleStart - tileStart);
            const int visibleLength = std::min(
                LaserTextureLength - textureLeft,
                std::max(1, static_cast<int>(std::ceil(visibleEnd - visibleStart))));

            sf::Sprite laser(playerTexture);
            laser.setTextureRect(sf::IntRect(
                { textureLeft, 176 },
                { visibleLength, AtlasCellSize }));
            laser.setOrigin({ 0.0f, AtlasCellSize * 0.5f });
            laser.setPosition(optionPosition + direction * visibleStart);
            laser.setRotation(sf::degrees(-90.0f + outwardAngle));
            laser.setScale({ 1.0f, 1.35f });
            laser.setColor(sf::Color(220, 235, 255, 205));
            window.draw(laser, sf::BlendAdd);
        }
    }
}

void PlayerWeapon::renderOptions(sf::RenderWindow& window) const
{
    if (!hasPlayerTexture || !optionsVisible)
    {
        return;
    }

    const float pulseProgress = std::fmod(innerPulseTime, OptionInnerPulseDuration)
                              / OptionInnerPulseDuration;
    const float innerScale = OptionInnerMaximumScale * (1.0f - pulseProgress * 0.55f);

    for (const sf::Vector2f position : optionPositions)
    {
        sf::Sprite outer(playerTexture);
        outer.setTextureRect(sf::IntRect({ 160, 144 }, { AtlasCellSize, AtlasCellSize }));
        outer.setOrigin({ AtlasCellSize * 0.5f, AtlasCellSize * 0.5f });
        outer.setPosition(position);
        outer.setScale({ OptionOuterScale, OptionOuterScale });
        window.draw(outer);

        sf::Sprite inner(playerTexture);
        inner.setTextureRect(sf::IntRect({ 80, 160 }, { AtlasCellSize, AtlasCellSize }));
        inner.setOrigin({ AtlasCellSize * 0.5f, AtlasCellSize * 0.5f });
        inner.setPosition(position);
        inner.setScale({ innerScale, innerScale });
        window.draw(inner);
    }
}

void PlayerWeapon::renderOptionGlows(sf::RenderWindow& window) const
{
    if (!shooting || lowSpeedMode || !hasGlowTexture)
    {
        return;
    }

    const int glowFrame = static_cast<int>(glowAnimationTime / GlowFrameDuration) % 4;

    for (const sf::Vector2f position : optionPositions)
    {
        sf::Sprite glow(glowTexture);
        glow.setTextureRect(sf::IntRect(
            { glowFrame * AtlasCellSize, 0 },
            { AtlasCellSize, AtlasCellSize }));
        glow.setOrigin({ AtlasCellSize * 0.5f, AtlasCellSize * 0.5f });
        glow.setPosition(position);
        glow.setScale({ 2.7f, 2.7f });
        window.draw(glow, sf::BlendAdd);
    }
}

void PlayerWeapon::renderLaserImpacts(sf::RenderWindow& window) const
{
    if (!hasPlayerTexture)
    {
        return;
    }

    for (const auto& particle : laserImpactParticles)
    {
        const float progress = std::min(1.0f, particle.age / particle.lifetime);
        const float scale = 1.6f + progress * 0.8f;
        const auto alpha = static_cast<std::uint8_t>((1.0f - progress) * 220.0f);

        sf::Sprite impact(playerTexture);
        impact.setTextureRect(sf::IntRect({ 32, 192 }, { 32, 32 }));
        impact.setOrigin({ 16.0f, 16.0f });
        impact.setPosition(particle.position);
        impact.setRotation(sf::degrees(90.0f));
        impact.setScale({ scale, scale });
        impact.setColor(sf::Color(210, 225, 255, alpha));
        window.draw(impact, sf::BlendAdd);
    }
}

void PlayerWeapon::renderProjectiles(sf::RenderWindow& window) const
{
    if (!hasPlayerTexture)
    {
        return;
    }

    for (const auto& projectile : projectiles)
    {
        if (!projectile.active)
        {
            continue;
        }

        sf::Sprite sprite(playerTexture);
        sprite.setOrigin({ MainProjectileWidth * 0.5f, MainProjectileHeight * 0.5f });
        sprite.setPosition(projectile.position);

        if (projectile.kind == ProjectileKind::MainCannon)
        {
            sprite.setTextureRect(sf::IntRect(
                { 0, 144 },
                { MainProjectileWidth, MainProjectileHeight }));
            sprite.setRotation(sf::degrees(-90.0f));
            sprite.setScale({ 1.6f, 1.6f });
            // 主炮保持淡而透明，让子机弹和激光成为更醒目的火力表现。
            sprite.setColor(sf::Color(220, 245, 255, 95));
            window.draw(sprite, sf::BlendAdd);
            continue;
        }
        else
        {
            sprite.setTextureRect(sf::IntRect(
                { 128, 192 },
                { MainProjectileWidth, MainProjectileHeight }));
            sprite.setRotation(sf::degrees(90.0f));
            sprite.setScale({ 1.4f, 1.4f });
        }

        window.draw(sprite);
    }
}

void PlayerWeapon::renderImpactEffects(sf::RenderWindow& window) const
{
    if (!hasPlayerTexture)
    {
        return;
    }

    for (const auto& effect : impactEffects)
    {
        sf::Sprite sprite(playerTexture);
        sprite.setPosition(effect.position);

        if (effect.kind == ImpactKind::MainCannon)
        {
            // 主炮命中依次使用第四行第 2、3、4 帧。
            sprite.setTextureRect(sf::IntRect(
                { (effect.frame + 1) * MainProjectileWidth, 144 },
                { MainProjectileWidth, MainProjectileHeight }));
            sprite.setOrigin({ MainProjectileWidth * 0.5f, MainProjectileHeight * 0.5f });
            sprite.setRotation(sf::degrees(-90.0f));

            // 当前帧后方叠加两层渐隐残影，使命中特效呈现向前流动的感觉。
            for (int trail = 0; trail < 3; ++trail)
            {
                const float scale = 2.1f - static_cast<float>(trail) * 0.18f;
                const auto alpha = static_cast<std::uint8_t>(235 - trail * 70);
                sprite.setPosition(effect.position + sf::Vector2f{ 0.0f, trail * 8.0f });
                sprite.setScale({ scale, scale });
                sprite.setColor(sf::Color(225, 255, 245, alpha));
                window.draw(sprite, sf::BlendAdd);
            }
            continue;
        }
        else
        {
            sprite.setTextureRect(sf::IntRect(
                { effect.frame * ImpactFrameSize, 224 },
                { ImpactFrameSize, ImpactFrameSize }));
            sprite.setOrigin({ ImpactFrameSize * 0.5f, ImpactFrameSize * 0.5f });
            sprite.setScale({ 1.4f, 1.4f });
        }

        window.draw(sprite);
    }
}
