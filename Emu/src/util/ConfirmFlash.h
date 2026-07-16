#pragma once

#include <SFML/Graphics/Color.hpp>

namespace ConfirmFlash
{
    // 按下确认键后，在 0.4 秒内执行“暗、亮、暗、亮”两次闪烁。
    constexpr float Duration = 0.4f;
    constexpr float PhaseDuration = 0.1f;

    inline sf::Color apply(sf::Color color, float elapsedTime)
    {
        if (elapsedTime >= Duration)
        {
            return color;
        }

        const int phase = static_cast<int>(elapsedTime / PhaseDuration);

        if (phase % 2 == 0)
        {
            color.a = 65;
        }

        return color;
    }
}
