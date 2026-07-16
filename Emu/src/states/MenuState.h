#pragma once

#include "../core/GameState.h"

#include <SFML/Graphics.hpp>

#include <array>
#include <string>
#include <vector>

class MenuState : public GameState
{
public:
    MenuState();

    std::optional<StateID> handleEvent(const sf::Event& event) override;
    std::optional<StateID> update(float dt) override;
    void render(sf::RenderWindow& window) override;

private:
    // 分别负责背景元素、菜单文字及当前选中项的视觉状态。
    void buildBackground();
    void buildMenuItems();
    void moveSelection(int direction);
    void refreshMenuStyle();

    // 菜单状态被重新创建时，用于恢复上一次停留的选项。
    static std::size_t rememberedSelection;

    sf::Font menuFont;
    sf::Texture backgroundTexture;
    bool hasFont;
    bool hasBackgroundTexture;

    // 标签保存菜单含义，Text 对象保存实际绘制样式。
    std::vector<std::string> menuLabels;
    std::vector<sf::Text> menuItems;
    std::size_t selectedIndex;

    // 预留的主菜单背景装饰元素，当前纯黑背景仅绘制选择条。
    sf::RectangleShape background;
    sf::CircleShape sunDisc;
    sf::RectangleShape titleBand;
    std::array<sf::CircleShape, 4> seasonOrbs;
    float pulseTime;
    bool confirmFlashActive;
    std::optional<StateID> pendingState;
};
