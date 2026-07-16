#pragma once

#include "../core/GameState.h"

#include <SFML/Graphics.hpp>

#include <vector>

// 暂停菜单覆盖在冻结的游戏画面上，并提供恢复、回标题和重新开始功能。
class PauseState : public GameState
{
public:
    PauseState();

    std::optional<StateID> handleEvent(const sf::Event& event) override;
    std::optional<StateID> update(float dt) override;
    void render(sf::RenderWindow& window) override;

private:
    void buildMenuItems();
    void moveSelection(int direction);
    void refreshMenuStyle();
    std::optional<StateID> confirmSelection() const;

    sf::Font pauseFont;
    bool hasFont;
    std::size_t selectedIndex;
    float pulseTime;
    bool confirmFlashActive;
    std::optional<StateID> pendingState;

    sf::RectangleShape dimLayer;
    std::vector<sf::Text> headingItems;
    std::vector<sf::Text> menuItems;
};
