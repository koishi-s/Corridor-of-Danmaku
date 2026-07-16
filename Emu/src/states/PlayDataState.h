#pragma once

#include "../core/GameState.h"

#include <SFML/Graphics.hpp>

#include <vector>

class PlayDataState : public GameState
{
public:
    PlayDataState();

    std::optional<StateID> handleEvent(const sf::Event& event) override;
    std::optional<StateID> update(float dt) override;
    void render(sf::RenderWindow& window) override;

private:
    void rebuildText();
    static std::string formatTime(double seconds);
    static std::string formatScore(std::uint32_t score);

    sf::Font font;
    sf::Texture backgroundTexture;
    bool hasFont;
    bool hasBackgroundTexture;
    std::vector<sf::Text> texts;
};
