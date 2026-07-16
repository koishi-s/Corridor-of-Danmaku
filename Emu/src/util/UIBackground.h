#pragma once

#include "../core/Constants.h"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>

namespace UIBackground
{
    inline bool loadFirstExisting(sf::Texture& texture,
                                  const std::filesystem::path& filename)
    {
        const std::array<std::filesystem::path, 3> roots = {
            "assets",
            "Emu/assets",
            "../../Emu/assets"
        };

        for (const auto& root : roots)
        {
            const std::filesystem::path path = root / filename;
            if (std::filesystem::exists(path) && texture.loadFromFile(path))
            {
                texture.setSmooth(true);
                return true;
            }
        }

        return false;
    }

    inline void drawCover(sf::RenderWindow& window,
                          const sf::Texture& texture,
                          sf::Color tint = sf::Color::White,
                          std::uint8_t dimAlpha = 0)
    {
        const sf::Vector2u textureSize = texture.getSize();
        if (textureSize.x == 0 || textureSize.y == 0)
        {
            return;
        }

        const float scale = std::max(
            Constants::WindowWidth / static_cast<float>(textureSize.x),
            Constants::WindowHeight / static_cast<float>(textureSize.y));
        const float width = static_cast<float>(textureSize.x) * scale;
        const float height = static_cast<float>(textureSize.y) * scale;

        sf::Sprite sprite(texture);
        sprite.setScale({ scale, scale });
        sprite.setPosition({
            (Constants::WindowWidth - width) * 0.5f,
            (Constants::WindowHeight - height) * 0.5f
        });
        sprite.setColor(tint);
        window.draw(sprite);

        if (dimAlpha > 0)
        {
            sf::RectangleShape dim({
                static_cast<float>(Constants::WindowWidth),
                static_cast<float>(Constants::WindowHeight)
            });
            dim.setFillColor(sf::Color(0, 0, 0, dimAlpha));
            window.draw(dim);
        }
    }
}
