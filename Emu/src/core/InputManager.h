#pragma once

#include <SFML/Window/Keyboard.hpp>

class InputManager
{
public:
    // 查询按键当前是否持续按下，适合处理角色移动等连续输入。
    static bool isKeyDown(sf::Keyboard::Key key);
};
