#include "EndingState.h"

#include "../core/Constants.h"
#include "../util/UIBackground.h"

#include <algorithm>
#include <cstdint>

EndingState::EndingState()
    : GameState(StateID::Ending)
    , endingFont()
    , backgroundTexture()
    , hasFont(false)
    , hasBackgroundTexture(false)
    , elapsedTime(0.0f)
{
    hasFont = endingFont.openFromFile("C:/Windows/Fonts/consola.ttf");
    if (!hasFont)
    {
        hasFont = endingFont.openFromFile("C:/Windows/Fonts/arial.ttf");
    }

    hasBackgroundTexture = UIBackground::loadFirstExisting(
        backgroundTexture,
        "background/title_bk01.png");
}

std::optional<StateID> EndingState::handleEvent(const sf::Event& event)
{
    if (event.is<sf::Event::KeyPressed>()
        || event.is<sf::Event::MouseButtonPressed>()
        || event.is<sf::Event::JoystickButtonPressed>())
    {
        return StateID::Menu;
    }

    return std::nullopt;
}

std::optional<StateID> EndingState::update(float dt)
{
    elapsedTime += dt;
    return std::nullopt;
}

void EndingState::render(sf::RenderWindow& window)
{
    window.clear(sf::Color(7, 8, 18));
    if (hasBackgroundTexture)
    {
        UIBackground::drawCover(window, backgroundTexture, sf::Color(245, 245, 255, 220), 112);
    }

    if (!hasFont)
    {
        return;
    }

    const float fade = std::clamp(elapsedTime / 1.2f, 0.0f, 1.0f);
    const auto alpha = static_cast<std::uint8_t>(255.0f * fade);

    sf::Text thanks(endingFont, "Thank you for playing!", 42);
    thanks.setOrigin({ thanks.getLocalBounds().size.x * 0.5f, 0.0f });
    thanks.setPosition({
        Constants::WindowWidth * 0.5f,
        Constants::WindowHeight * 0.42f
    });
    thanks.setFillColor(sf::Color(245, 240, 255, alpha));
    window.draw(thanks);

    sf::Text nextDream(endingFont, "see you next dream...", 22);
    nextDream.setOrigin({
        0.0f,
        0.0f
    });
    const sf::FloatRect thanksBounds = thanks.getGlobalBounds();
    nextDream.setPosition({
        thanksBounds.position.x + thanksBounds.size.x - nextDream.getLocalBounds().size.x,
        thanksBounds.position.y + thanksBounds.size.y + 18.0f
    });
    nextDream.setFillColor(sf::Color(180, 205, 255, alpha));
    window.draw(nextDream);
}
