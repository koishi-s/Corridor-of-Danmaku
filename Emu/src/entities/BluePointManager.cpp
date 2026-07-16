#include "BluePointManager.h"

#include "../core/Constants.h"
#include "../util/MathUtil.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>

namespace
{
    constexpr int ItemFrameSize = 16;
    constexpr int ItemTextureLeft = 208;
    constexpr int ItemTextureTop = 0;
    constexpr float ItemVisualScale = 2.0f;
    constexpr float FallingSpeed = 125.0f;
    constexpr float AttractionSpeed = 980.0f;
    constexpr float CollectionRadius = 26.0f;
    constexpr std::uint32_t BaseScoreValue = 1000;
    constexpr std::uint32_t BorderScoreValue = 2000;
    constexpr float BurstRadius = 34.0f;
}

BluePointManager::BluePointManager()
    : texture()
    , hasTexture(false)
    , items()
{
    loadTexture();
}

void BluePointManager::spawn(const std::vector<sf::Vector2f>& positions)
{
    const sf::FloatRect playBounds(
        { Constants::PlayAreaLeft, Constants::PlayAreaTop },
        { Constants::PlayAreaWidth, Constants::PlayAreaHeight });

    items.reserve(items.size() + positions.size());
    for (const sf::Vector2f position : positions)
    {
        if (playBounds.contains(position))
        {
            items.push_back({ position, { 0.0f, FallingSpeed }, 0.0f, false });
        }
    }
}

void BluePointManager::spawnBurst(sf::Vector2f center, std::size_t count)
{
    if (count == 0)
    {
        return;
    }

    std::vector<sf::Vector2f> positions;
    positions.reserve(count);
    for (std::size_t i = 0; i < count; ++i)
    {
        const float ratio = static_cast<float>(i) / static_cast<float>(count);
        const float angle = ratio * MathUtil::Pi * 2.0f;
        const float radius = BurstRadius * (0.55f + 0.45f * static_cast<float>(i % 3) / 2.0f);
        positions.push_back({
            center.x + std::cos(angle) * radius,
            center.y + std::sin(angle) * radius
        });
    }

    spawn(positions);
}

BluePointManager::CollectionResult BluePointManager::update(float dt,
                                                            bool playerPresent,
                                                            sf::Vector2f playerPosition,
                                                            bool autoCollectActive,
                                                            bool doubleScoreActive)
{
    CollectionResult result;

    for (auto& item : items)
    {
        item.age += dt;

        if (playerPresent)
        {
            if (autoCollectActive)
            {
                item.autoCollect = true;
            }

            const sf::Vector2f difference = playerPosition - item.position;
            const float distance = std::sqrt(
                difference.x * difference.x + difference.y * difference.y);

            if (distance <= CollectionRadius)
            {
                result.score += doubleScoreActive ? BorderScoreValue : BaseScoreValue;
                ++result.pointCount;
                item.position.y = Constants::PlayAreaTop + Constants::PlayAreaHeight + 1000.0f;
                continue;
            }

            if (item.autoCollect)
            {
                item.position += MathUtil::normalize(difference) * AttractionSpeed * dt;
            }
            else
            {
                item.position += item.velocity * dt;
            }
        }
        else
        {
            item.position += item.velocity * dt;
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

    return result;
}

void BluePointManager::render(sf::RenderWindow& window) const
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
        sprite.setColor(sf::Color(185, 225, 255, 210));
        window.draw(sprite);
    }

    window.setView(previousView);
}

void BluePointManager::clear()
{
    items.clear();
}

void BluePointManager::resetAutoCollect()
{
    for (auto& item : items)
    {
        item.autoCollect = false;
    }
}

std::size_t BluePointManager::itemCount() const
{
    return items.size();
}

void BluePointManager::loadTexture()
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
