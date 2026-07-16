#pragma once

#include "Player.h"

#include <SFML/Graphics.hpp>

#include <vector>

// 管理自机 Bomb 的双层主波、连续冲击波、倾斜控制和矩形伤害判定。
class PlayerBomb
{
public:
    PlayerBomb();

    void activate(const Player& player);
    void update(float dt, const Player& player);
    void render(sf::RenderWindow& window) const;

    bool isActive() const;
    bool hitsCircle(sf::Vector2f center, float radius) const;

private:
    struct Shockwave
    {
        float age;
    };

    void loadTextures();
    sf::Vector2f direction() const;
    float beamLength() const;
    float visualStrength() const;
    void renderBeam(sf::RenderWindow& window) const;
    void renderShockwaves(sf::RenderWindow& window) const;

    sf::Texture beamTexture;
    sf::Texture shockwaveTexture;
    bool hasBeamTexture;
    bool hasShockwaveTexture;
    bool active;
    float elapsedTime;
    float shockwaveTimer;
    float angleDegrees;
    sf::Vector2f origin;
    std::vector<Shockwave> shockwaves;
};
