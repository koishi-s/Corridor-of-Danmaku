#pragma once

#include "../core/GameState.h"

#include <SFML/Graphics.hpp>

#include <optional>

class EndingState : public GameState
{
public:
    EndingState();

    std::optional<StateID> handleEvent(const sf::Event& event) override;
    std::optional<StateID> update(float dt) override;
    void render(sf::RenderWindow& window) override;

private:
    sf::Font endingFont;
    sf::Texture backgroundTexture;
    bool hasFont;
    bool hasBackgroundTexture;
    float elapsedTime;
};
