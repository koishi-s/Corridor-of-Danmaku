#pragma once

#include "../core/GameState.h"

#include <SFML/Graphics.hpp>

// 在指定时间内显示加载画面，计时结束后自动进入目标状态。
class LoadingState : public GameState
{
public:
    LoadingState(StateID loadingId, StateID destination);

    std::optional<StateID> handleEvent(const sf::Event& event) override;
    std::optional<StateID> update(float dt) override;
    void render(sf::RenderWindow& window) override;

private:
    void loadImage();

    StateID destinationState;
    float elapsedTime;
    sf::Texture switchBackgroundTexture;
    sf::Texture loadingTexture;
    sf::Sprite loadingSprite;
    bool hasSwitchBackground;
    bool hasImage;
};
