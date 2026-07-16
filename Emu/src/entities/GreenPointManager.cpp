#include "GreenPointManager.h"

#include "../core/Constants.h"
#include "../util/MathUtil.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>

namespace
{
    constexpr int ItemFrameSize = 16;
    constexpr int ItemTextureLeft = 192;
    constexpr int ItemTextureTop = 48;
    constexpr float ItemVisualScale = 2.0f;
    constexpr float AttractionSpeed = 920.0f;
    constexpr float FallingSpeed = 170.0f;
    constexpr float CollectionRadius = 24.0f;
    constexpr std::uint32_t PointValue = 100;
}

GreenPointManager::GreenPointManager()
    : texture()
    , hasTexture(false)
    , items()
{
    loadTexture();
}

void GreenPointManager::spawn(const std::vector<sf::Vector2f>& positions)
{
    const sf::FloatRect playBounds(
        { Constants::PlayAreaLeft, Constants::PlayAreaTop },
        { Constants::PlayAreaWidth, Constants::PlayAreaHeight });

    items.reserve(items.size() + positions.size());
    for (const sf::Vector2f position : positions)
    {
        if (playBounds.contains(position))
        {
            items.push_back({ position });
        }
    }
}

std::uint32_t GreenPointManager::update(float dt,
                                        bool playerPresent,
                                        sf::Vector2f playerPosition)
{
    std::uint32_t collectedCount = 0;

    for (auto& item : items)
    {
        if (playerPresent)
        {
            const sf::Vector2f difference = playerPosition - item.position;
            const float distance = std::sqrt(
                difference.x * difference.x + difference.y * difference.y);

            if (distance <= CollectionRadius)
            {
                ++collectedCount;
                item.position.y = Constants::PlayAreaTop + Constants::PlayAreaHeight + 1000.0f;
                continue;
            }

            item.position += MathUtil::normalize(difference) * AttractionSpeed * dt;
        }
        else
        {
            item.position.y += FallingSpeed * dt;
        }
    }

    const float removalBottom = Constants::PlayAreaTop + Constants::PlayAreaHeight + 48.0f;
    items.erase(
        std::remove_if(items.begin(), items.end(),
            [removalBottom](const Item& item)
            {
                return item.position.y > removalBottom;
            }),
        items.end());

    return collectedCount * PointValue;
}

void GreenPointManager::render(sf::RenderWindow& window) const
{
    if (!hasTexture || items.empty())
    {
        return;
    }

    const sf::View previousView = window.getView();
    sf::View clippedView = previousView;
    const sf::FloatRect viewport = previousView.getViewport();
    clippedView.setScissor(sf::FloatRect(
        {
            viewport.position.x
                + viewport.size.x * Constants::PlayAreaLeft / Constants::WindowWidth,
            viewport.position.y
                + viewport.size.y * Constants::PlayAreaTop / Constants::WindowHeight
        },
        {
            viewport.size.x * Constants::PlayAreaWidth / Constants::WindowWidth,
            viewport.size.y * Constants::PlayAreaHeight / Constants::WindowHeight
        }));
    window.setView(clippedView);

    for (const auto& item : items)
    {
        sf::Sprite sprite(texture);
        sprite.setTextureRect(sf::IntRect(
            { ItemTextureLeft, ItemTextureTop },
            { ItemFrameSize, ItemFrameSize }));
        sprite.setOrigin({ ItemFrameSize * 0.5f, ItemFrameSize * 0.5f });
        sprite.setPosition(item.position);
        sprite.setScale({ ItemVisualScale, ItemVisualScale });
        sprite.setColor(sf::Color(215, 255, 220, 155));
        window.draw(sprite);
    }

    window.setView(previousView);
}

void GreenPointManager::clear()
{
    items.clear();
}

std::size_t GreenPointManager::itemCount() const
{
    return items.size();
}

void GreenPointManager::loadTexture()
{
    const std::array<std::filesystem::path, 3> candidates = {
        "assets/bullet/item.png",
        "Emu/assets/bullet/item.png",
        "../../Emu/assets/bullet/item.png"
    };

    for (const auto& path : candidates)
    {
        if (texture.loadFromFile(path))
        {
            hasTexture = true;
            texture.setSmooth(false);
            return;
        }
    }
}
