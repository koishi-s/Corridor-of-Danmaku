#pragma once

#include "../core/GameState.h"

#include <SFML/Graphics.hpp>

#include <string>
#include <vector>

// 游戏说明界面包含目录和内容两层，目录操作方式与主菜单保持一致。
class ManualState : public GameState
{
public:
    ManualState();

    std::optional<StateID> handleEvent(const sf::Event& event) override;
    std::optional<StateID> update(float dt) override;
    void render(sf::RenderWindow& window) override;

private:
    void buildIndex();
    void buildContent(std::size_t sectionIndex);
    void moveSelection(int direction);
    void refreshMenuStyle();
    void addDisplayText(const sf::String& content, unsigned int size, sf::Vector2f position,
                        sf::Color color, bool emphasized = false);

    sf::Font manualFont;
    sf::Texture backgroundTexture;
    bool hasFont;
    bool hasBackgroundTexture;
    bool showingContent;
    std::size_t selectedIndex;
    float pulseTime;
    bool confirmFlashActive;

    std::vector<sf::String> sectionLabels;
    std::vector<sf::Text> menuItems;
    std::vector<sf::Text> displayItems;
};
