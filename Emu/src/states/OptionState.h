#pragma once

#include "../core/GameState.h"

#include <SFML/Graphics.hpp>

#include <vector>

// 全局设置界面，目前负责背景音乐和音效音量。
class OptionState : public GameState
{
public:
    OptionState();

    std::optional<StateID> handleEvent(const sf::Event& event) override;
    std::optional<StateID> update(float dt) override;
    void render(sf::RenderWindow& window) override;

private:
    void buildMenuItems();
    void moveSelection(int direction);
    void adjustSelectedVolume(int direction);
    void refreshMenuText();
    void refreshMenuStyle();

    sf::Font optionFont;
    sf::Texture backgroundTexture;
    bool hasFont;
    bool hasBackgroundTexture;
    std::size_t selectedIndex;
    float pulseTime;
    bool confirmFlashActive;
    std::optional<StateID> pendingState;

    std::vector<sf::Text> menuItems;
    std::vector<sf::Text> headingItems;
};
