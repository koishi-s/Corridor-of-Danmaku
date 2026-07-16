#include "Player.h"

#include "../core/Constants.h"
#include "../core/InputManager.h"
#include "../core/SoundManager.h"
#include "../util/MathUtil.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>

namespace
{
    constexpr int PlayerFrameWidth = 32;
    constexpr int PlayerFrameHeight = 48;
    constexpr int PlayerFrameCount = 8;
    constexpr float PlayerVisualScale = 2.0f;
    constexpr int NeutralAnimationRow = 0;
    constexpr int LeftAnimationRow = 1;
    constexpr int RightAnimationRow = 2;
    constexpr float AnimationFrameDuration = 0.09f;

    constexpr int HitboxFrameSize = 64;
    constexpr float HitboxVisualScale = 2.0f;
    constexpr float HitboxRotationSpeed = 120.0f;
    constexpr float FastMoveSpeed = 520.0f;
    constexpr float SlowMoveSpeed = 240.0f;
    constexpr float BombMoveSpeed = 100.0f;
    constexpr float CollisionRadius = 6.0f;
    constexpr float RespawnDelayDuration = 1.0f;
    constexpr float RespawnRiseSpeed = 400.0f;
    constexpr float RespawnInvincibilityDuration = 3.0f;
    constexpr float BlinkCycleDuration = 0.14f;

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

Player::Player()
    : playerTexture()
    , playerSprite(playerTexture)
    , hitboxTexture()
    , hitboxSprite(hitboxTexture)
    , spawnPosition(
          Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f,
          Constants::PlayAreaTop + Constants::PlayAreaHeight - 80.0f)
    , hasPlayerTexture(false)
    , hasHitboxTexture(false)
    , animationRow(NeutralAnimationRow)
    , animationFrame(0)
    , animationTime(0.0f)
    , lowSpeedMode(false)
    , damagedState(false)
    , lives(2)
    , bombs(3)
    , respawnDelayTime(0.0f)
    , invincibilityTime(0.0f)
    , blinkTime(0.0f)
    , respawning(false)
{
    loadTextures();

    playerSprite.setOrigin({ PlayerFrameWidth * 0.5f, PlayerFrameHeight * 0.5f });
    playerSprite.setScale({ PlayerVisualScale, PlayerVisualScale });
    playerSprite.setPosition(spawnPosition);

    hitboxSprite.setOrigin({ HitboxFrameSize * 0.5f, HitboxFrameSize * 0.5f });
    hitboxSprite.setScale({ HitboxVisualScale, HitboxVisualScale });
    hitboxSprite.setPosition(playerSprite.getPosition());

    updateTextureRect();
    updateHitboxAppearance();
}

void Player::update(float dt, bool forceLowSpeed)
{
    if (respawning)
    {
        if (respawnDelayTime > 0.0f)
        {
            respawnDelayTime = std::max(0.0f, respawnDelayTime - dt);
            blinkTime += dt;
            hitboxSprite.setPosition(playerSprite.getPosition());
            return;
        }

        sf::Vector2f position = playerSprite.getPosition();
        position.x = spawnPosition.x;
        position.y = std::max(spawnPosition.y, position.y - RespawnRiseSpeed * dt);
        playerSprite.setPosition(position);
        lowSpeedMode = false;
        updateAnimation(dt, { 0.0f, -1.0f });
        blinkTime += dt;

        if (position.y <= spawnPosition.y)
        {
            respawning = false;
            invincibilityTime = RespawnInvincibilityDuration;
            setDamaged(false);
        }

        hitboxSprite.setPosition(playerSprite.getPosition());
        return;
    }

    if (invincibilityTime > 0.0f)
    {
        invincibilityTime = std::max(0.0f, invincibilityTime - dt);
        blinkTime += dt;

        if (invincibilityTime <= 0.0f)
        {
            blinkTime = 0.0f;
            setDamaged(false);
        }
    }

    updateMovement(dt, forceLowSpeed);
    hitboxSprite.setPosition(playerSprite.getPosition());

    if (lowSpeedMode)
    {
        hitboxSprite.rotate(sf::degrees(HitboxRotationSpeed * dt));
    }
}

void Player::render(sf::RenderWindow& window) const
{
    renderBody(window);
    renderHitbox(window);
}

void Player::renderBody(sf::RenderWindow& window) const
{
    const bool visibleDuringBlink = !isWaitingToRespawn()
                                 && (!isInvincible()
                                 || std::fmod(blinkTime, BlinkCycleDuration)
                                        < BlinkCycleDuration * 0.5f);

    if (hasPlayerTexture && visibleDuringBlink)
    {
        window.draw(playerSprite);
    }
}

void Player::renderHitbox(sf::RenderWindow& window) const
{
    if (lowSpeedMode && hasHitboxTexture && !isWaitingToRespawn())
    {
        window.draw(hitboxSprite);
    }
}

void Player::setDamaged(bool damaged)
{
    if (damagedState == damaged)
    {
        return;
    }

    damagedState = damaged;
    updateHitboxAppearance();
}

bool Player::isDamaged() const
{
    return damagedState;
}

bool Player::isLowSpeed() const
{
    return lowSpeedMode;
}

int Player::lifeCount() const
{
    return lives;
}

int Player::bombCount() const
{
    return bombs;
}

bool Player::consumeBomb()
{
    if (bombs <= 0)
    {
        return false;
    }

    --bombs;
    return true;
}

bool Player::consumeLife()
{
    if (lives <= 0)
    {
        return false;
    }

    --lives;
    return true;
}

void Player::addLife()
{
    lives = std::min(lives + 1, 8);
    SoundManager::play(SoundEffect::LifeUp);
}

void Player::addBomb()
{
    bombs = std::min(bombs + 1, 8);
    SoundManager::play(SoundEffect::BombUp);
}

void Player::resetBombs(int count)
{
    bombs = std::clamp(count, 0, 8);
}

void Player::setLifeCount(int count)
{
    lives = std::max(0, count);
}

void Player::beginRespawn()
{
    respawning = true;
    respawnDelayTime = RespawnDelayDuration;
    invincibilityTime = 0.0f;
    blinkTime = 0.0f;
    lowSpeedMode = false;
    setDamaged(true);

    const float spriteHalfHeight = PlayerFrameHeight * PlayerVisualScale * 0.5f;
    playerSprite.setPosition({
        spawnPosition.x,
        Constants::PlayAreaTop + Constants::PlayAreaHeight + spriteHalfHeight
    });
    hitboxSprite.setPosition(playerSprite.getPosition());

    animationRow = NeutralAnimationRow;
    animationFrame = 0;
    animationTime = 0.0f;
    updateTextureRect();
}

bool Player::isRespawning() const
{
    return respawning;
}

bool Player::isWaitingToRespawn() const
{
    return respawning && respawnDelayTime > 0.0f;
}

bool Player::isInvincible() const
{
    return respawning || invincibilityTime > 0.0f;
}

sf::Vector2f Player::position() const
{
    return playerSprite.getPosition();
}

sf::Vector2f Player::hitboxCenter() const
{
    return playerSprite.getPosition();
}

float Player::hitboxRadius() const
{
    return CollisionRadius;
}

void Player::loadTextures()
{
    const std::array<std::filesystem::path, 3> playerCandidates = {
        "assets/player/pl01/pl01.png",
        "Emu/assets/player/pl01/pl01.png",
        "../../Emu/assets/player/pl01/pl01.png"
    };

    const std::array<std::filesystem::path, 3> hitboxCandidates = {
        "assets/effect/eff_sloweffect.png",
        "Emu/assets/effect/eff_sloweffect.png",
        "../../Emu/assets/effect/eff_sloweffect.png"
    };

    hasPlayerTexture = loadFirstExisting(playerTexture, playerCandidates);
    hasHitboxTexture = loadFirstExisting(hitboxTexture, hitboxCandidates);
    playerTexture.setSmooth(false);
    hitboxTexture.setSmooth(false);

    if (hasPlayerTexture)
    {
        playerSprite.setTexture(playerTexture, true);
    }

    if (hasHitboxTexture)
    {
        hitboxSprite.setTexture(hitboxTexture, true);
    }
}

void Player::updateMovement(float dt, bool forceLowSpeed)
{
    sf::Vector2f movement(0.0f, 0.0f);

    if (InputManager::isKeyDown(sf::Keyboard::Key::Left))
    {
        movement.x -= 1.0f;
    }
    if (InputManager::isKeyDown(sf::Keyboard::Key::Right))
    {
        movement.x += 1.0f;
    }
    if (InputManager::isKeyDown(sf::Keyboard::Key::Up))
    {
        movement.y -= 1.0f;
    }
    if (InputManager::isKeyDown(sf::Keyboard::Key::Down))
    {
        movement.y += 1.0f;
    }

    lowSpeedMode = forceLowSpeed || InputManager::isKeyDown(sf::Keyboard::Key::LShift);
    const float speed = forceLowSpeed ? BombMoveSpeed
                      : lowSpeedMode ? SlowMoveSpeed
                                     : FastMoveSpeed;
    playerSprite.move(MathUtil::normalize(movement) * speed * dt);

    sf::Vector2f position = playerSprite.getPosition();
    position.x = std::clamp(
        position.x,
        Constants::PlayAreaLeft + PlayerFrameWidth * PlayerVisualScale * 0.5f,
        Constants::PlayAreaLeft + Constants::PlayAreaWidth
            - PlayerFrameWidth * PlayerVisualScale * 0.5f);
    position.y = std::clamp(
        position.y,
        Constants::PlayAreaTop + PlayerFrameHeight * PlayerVisualScale * 0.5f,
        Constants::PlayAreaTop + Constants::PlayAreaHeight
            - PlayerFrameHeight * PlayerVisualScale * 0.5f);
    playerSprite.setPosition(position);

    updateAnimation(dt, movement);
}

void Player::updateAnimation(float dt, sf::Vector2f movement)
{
    const int nextRow = movement.x < 0.0f ? LeftAnimationRow
                      : movement.x > 0.0f ? RightAnimationRow
                                          : NeutralAnimationRow;

    if (nextRow != animationRow)
    {
        animationRow = nextRow;
        animationFrame = 0;
        animationTime = 0.0f;
        updateTextureRect();
    }

    animationTime += dt;

    while (animationTime >= AnimationFrameDuration)
    {
        animationTime -= AnimationFrameDuration;
        animationFrame = (animationFrame + 1) % PlayerFrameCount;
        updateTextureRect();
    }
}

void Player::updateTextureRect()
{
    playerSprite.setTextureRect(sf::IntRect(
        { animationFrame * PlayerFrameWidth, animationRow * PlayerFrameHeight },
        { PlayerFrameWidth, PlayerFrameHeight }));
}

void Player::updateHitboxAppearance()
{
    const int left = damagedState ? HitboxFrameSize : 0;
    hitboxSprite.setTextureRect(sf::IntRect(
        { left, 0 },
        { HitboxFrameSize, HitboxFrameSize }));
}
