#pragma once

#include <SFML/System/Vector2.hpp>

namespace MathUtil
{
    // 弹幕方向、速度和距离计算所需的基础二维数学工具。
    constexpr float Pi = 3.14159265358979323846f;

    float dot(sf::Vector2f a, sf::Vector2f b);
    float length(sf::Vector2f value);
    float distance(sf::Vector2f a, sf::Vector2f b);
    sf::Vector2f normalize(sf::Vector2f value);
    sf::Vector2f fromAngle(float radians, float speed = 1.0f);
    float degreesToRadians(float degrees);
}
