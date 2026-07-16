#pragma once

#include "../core/GameState.h"
#include "../entities/Bullet.h"

#include <SFML/Graphics.hpp>

#include <array>
#include <string>
#include <vector>

// Practice 当前作为弹型样例页，沿用正式游戏的战斗区和右侧信息栏布局。
class PracticeState : public GameState
{
public:
    PracticeState();

    std::optional<StateID> handleEvent(const sf::Event& event) override;
    std::optional<StateID> update(float dt) override;
    void render(sf::RenderWindow& window) override;

private:
    void buildSamples();
    void renderSample(sf::RenderWindow& window, const Bullet& bullet, std::size_t index) const;
    void renderSidePanel(sf::RenderWindow& window) const;
    void drawCenteredText(sf::RenderWindow& window,
                          const std::string& content,
                          sf::Vector2f position,
                          unsigned int size,
                          sf::Color color) const;

    sf::RectangleShape playArea;
    sf::RectangleShape sidePanel;
    sf::Font font;
    bool hasFont;
    std::vector<Bullet> samples;
    std::array<std::string, 12> sampleNames;
};
