#pragma once

#include <SFML/Graphics.hpp>

// 玩家自机，负责移动动画、低速判定点和后续碰撞所需的判定数据。
class Player
{
public:
    Player();

    void update(float dt, bool forceLowSpeed = false);
    void render(sf::RenderWindow& window) const;
    void renderBody(sf::RenderWindow& window) const;
    void renderHitbox(sf::RenderWindow& window) const;

    void setDamaged(bool damaged);
    bool isDamaged() const;
    bool isLowSpeed() const;
    int lifeCount() const;
    int bombCount() const;
    bool consumeBomb();
    bool consumeLife();
    void addLife();
    void addBomb();
    void resetBombs(int count = 3);
    void setLifeCount(int count);
    void beginRespawn();
    bool isRespawning() const;
    bool isWaitingToRespawn() const;
    bool isInvincible() const;

    sf::Vector2f position() const;
    sf::Vector2f hitboxCenter() const;
    float hitboxRadius() const;

private:
    void loadTextures();
    void updateMovement(float dt, bool forceLowSpeed);
    void updateAnimation(float dt, sf::Vector2f movement);
    void updateTextureRect();
    void updateHitboxAppearance();

    sf::Texture playerTexture;
    sf::Sprite playerSprite;
    sf::Texture hitboxTexture;
    sf::Sprite hitboxSprite;
    sf::Vector2f spawnPosition;
    bool hasPlayerTexture;
    bool hasHitboxTexture;

    int animationRow;
    int animationFrame;
    float animationTime;
    bool lowSpeedMode;
    bool damagedState;
    int lives;
    int bombs;
    float respawnDelayTime;
    float invincibilityTime;
    float blinkTime;
    bool respawning;
};
