#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

namespace Collision
{
    // 第一阶段提供圆形判定和点对矩形判定，供玩家、子弹与场地共用。
    bool circleCircle(sf::Vector2f aPosition, float aRadius, sf::Vector2f bPosition, float bRadius);
    bool pointInRect(sf::Vector2f point, const sf::FloatRect& rect);
}
