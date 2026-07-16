#include "MathUtil.h"

#include <cmath>

namespace MathUtil
{
    float dot(sf::Vector2f a, sf::Vector2f b)
    {
        return a.x * b.x + a.y * b.y;
    }

    float length(sf::Vector2f value)
    {
        return std::sqrt(dot(value, value));
    }

    float distance(sf::Vector2f a, sf::Vector2f b)
    {
        return length(a - b);
    }

    sf::Vector2f normalize(sf::Vector2f value)
    {
        const float currentLength = length(value);

        // 零向量没有方向，直接返回零以避免除以零。
        if (currentLength == 0.0f)
        {
            return { 0.0f, 0.0f };
        }

        return value / currentLength;
    }

    sf::Vector2f fromAngle(float radians, float speed)
    {
        return { std::cos(radians) * speed, std::sin(radians) * speed };
    }

    float degreesToRadians(float degrees)
    {
        return degrees * Pi / 180.0f;
    }
}
