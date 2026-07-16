#pragma once

#include "../core/GameState.h"

#include <SFML/Graphics.hpp>

#include <vector>

// 玩家生命数归零后显示的死亡结算菜单。
class GameOverState : public GameState
{
public:
    GameOverState();

    std::optional<StateID> handleEvent(const sf::Event& event) override;
    std::optional<StateID> update(float dt) override;
    void render(sf::RenderWindow& window) override;

private:
    void buildMenuItems();
    void moveSelection(int direction);
    void refreshMenuStyle();
    std::optional<StateID> selectedDestination() const;

    sf::Font gameOverFont;
    bool hasFont;
    std::size_t selectedIndex;
    float confirmTime;
    bool confirmFlashActive;
    std::optional<StateID> pendingState;

    sf::RectangleShape dimLayer;
    std::vector<sf::Text> headingItems;
    std::vector<sf::Text> menuItems;
};
