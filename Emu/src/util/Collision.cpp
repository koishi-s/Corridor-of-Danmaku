#include "Collision.h"

#include "MathUtil.h"

namespace Collision
{
    bool circleCircle(sf::Vector2f aPosition, float aRadius, sf::Vector2f bPosition, float bRadius)
    {
        // 两圆心距离不大于半径之和时视为发生碰撞。
        const float radiusSum = aRadius + bRadius;
        return MathUtil::distance(aPosition, bPosition) <= radiusSum;
    }

    bool pointInRect(sf::Vector2f point, const sf::FloatRect& rect)
    {
        return rect.contains(point);
    }
}
