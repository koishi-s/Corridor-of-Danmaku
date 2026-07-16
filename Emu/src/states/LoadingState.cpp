#include "LoadingState.h"

#include "../core/Constants.h"
#include "../util/UIBackground.h"

#include <array>
#include <cmath>
#include <filesystem>

namespace
{
    constexpr float LoadingDuration = 2.0f;
    constexpr float RightMargin = 30.0f;
    constexpr float BottomMargin = 24.0f;
}

LoadingState::LoadingState(StateID loadingId, StateID destination)
    : GameState(loadingId)
    , destinationState(destination)
    , elapsedTime(0.0f)
    , switchBackgroundTexture()
    , loadingTexture()
    , loadingSprite(loadingTexture)
    , hasSwitchBackground(false)
    , hasImage(false)
{
    loadImage();
}

std::optional<StateID> LoadingState::handleEvent(const sf::Event&)
{
    return std::nullopt;
}

std::optional<StateID> LoadingState::update(float dt)
{
    elapsedTime += dt;

    if (hasImage)
    {
        const float pulse = (std::sin(elapsedTime * 10.0f) + 1.0f) * 0.5f;
        const auto alpha = static_cast<std::uint8_t>(80.0f + pulse * 175.0f);
        loadingSprite.setColor(sf::Color(255, 255, 255, alpha));
    }

    if (elapsedTime >= LoadingDuration)
    {
        return destinationState;
    }

    return std::nullopt;
}

void LoadingState::render(sf::RenderWindow& window)
{
    window.clear(sf::Color::Black);
    if (hasSwitchBackground)
    {
        UIBackground::drawCover(window, switchBackgroundTexture, sf::Color(255, 255, 255, 235), 36);
    }

    if (hasImage)
    {
        window.draw(loadingSprite);
    }
}

void LoadingState::loadImage()
{
    hasSwitchBackground = UIBackground::loadFirstExisting(
        switchBackgroundTexture,
        "loading/eff_switchbg.png");

    const std::array<std::filesystem::path, 3> candidates = {
        "assets/fonts/loading.png",
        "Emu/assets/fonts/loading.png",
        "../../Emu/assets/fonts/loading.png"
    };

    for (const auto& path : candidates)
    {
        if (!std::filesystem::exists(path) || !loadingTexture.loadFromFile(path))
        {
            continue;
        }

        hasImage = true;
        loadingSprite.setTexture(loadingTexture, true);

        const sf::Vector2u imageSize = loadingTexture.getSize();
        loadingSprite.setPosition({
            static_cast<float>(Constants::WindowWidth - imageSize.x) - RightMargin,
            static_cast<float>(Constants::WindowHeight - imageSize.y) - BottomMargin
        });
        return;
    }
}
