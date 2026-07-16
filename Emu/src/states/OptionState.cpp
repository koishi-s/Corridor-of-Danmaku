#include "OptionState.h"

#include "../core/GameSettings.h"
#include "../core/SoundManager.h"
#include "../util/ConfirmFlash.h"
#include "../util/UIBackground.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace
{
    std::string formatVolume(const std::string& label, int volume)
    {
        std::ostringstream stream;
        stream << std::left << std::setw(14) << label
               << std::right << std::setw(3) << volume << '%';
        return stream.str();
    }
}

OptionState::OptionState()
    : GameState(StateID::Option)
    , optionFont()
    , backgroundTexture()
    , hasFont(false)
    , hasBackgroundTexture(false)
    , selectedIndex(0)
    , pulseTime(0.0f)
    , confirmFlashActive(false)
    , pendingState(std::nullopt)
    , menuItems()
    , headingItems()
{
    hasFont = optionFont.openFromFile("C:/Windows/Fonts/consola.ttf");
    if (!hasFont)
    {
        hasFont = optionFont.openFromFile("C:/Windows/Fonts/arial.ttf");
    }

    hasBackgroundTexture = UIBackground::loadFirstExisting(
        backgroundTexture,
        "background/title_bk01.png");
    buildMenuItems();
}

std::optional<StateID> OptionState::handleEvent(const sf::Event& event)
{
    if (confirmFlashActive)
    {
        return std::nullopt;
    }

    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Up)
        {
            moveSelection(-1);
        }
        else if (key->code == sf::Keyboard::Key::Down)
        {
            moveSelection(1);
        }
        else if (key->code == sf::Keyboard::Key::Left)
        {
            adjustSelectedVolume(-1);
        }
        else if (key->code == sf::Keyboard::Key::Right)
        {
            adjustSelectedVolume(1);
        }
        else if (key->code == sf::Keyboard::Key::Z && selectedIndex == 2)
        {
            SoundManager::play(SoundEffect::Confirm);
            pendingState = StateID::Menu;
            confirmFlashActive = true;
            pulseTime = 0.0f;
            refreshMenuStyle();
        }
        else if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::X)
        {
            SoundManager::play(SoundEffect::Cancel);
            return StateID::Menu;
        }
    }

    return std::nullopt;
}

std::optional<StateID> OptionState::update(float dt)
{
    if (confirmFlashActive)
    {
        pulseTime += dt;
        refreshMenuStyle();

        if (pulseTime >= ConfirmFlash::Duration)
        {
            confirmFlashActive = false;
            refreshMenuStyle();

            const std::optional<StateID> nextState = pendingState;
            pendingState.reset();
            return nextState;
        }
    }

    return std::nullopt;
}

void OptionState::render(sf::RenderWindow& window)
{
    window.clear(sf::Color::Black);
    if (hasBackgroundTexture)
    {
        UIBackground::drawCover(window, backgroundTexture, sf::Color(245, 245, 255, 230), 96);
    }

    for (const auto& heading : headingItems)
    {
        window.draw(heading);
    }

    for (const auto& item : menuItems)
    {
        window.draw(item);
    }
}

void OptionState::buildMenuItems()
{
    if (!hasFont)
    {
        return;
    }

    sf::Text title(optionFont, "Option", 72);
    title.setPosition({ 510.0f, 40.0f });
    title.setFillColor(sf::Color(255, 245, 235));
    title.setOutlineColor(sf::Color(70, 0, 20));
    title.setOutlineThickness(2.0f);
    headingItems.push_back(title);

    constexpr float startX = 150.0f;
    constexpr float startY = 615.0f;
    constexpr float lineHeight = 82.0f;

    menuItems.reserve(3);

    for (std::size_t i = 0; i < 3; ++i)
    {
        sf::Text text(optionFont, "", 46);
        text.setPosition({ startX, startY + static_cast<float>(i) * lineHeight });
        text.setOutlineThickness(3.0f);
        menuItems.push_back(text);
    }

    refreshMenuText();
    refreshMenuStyle();
}

void OptionState::moveSelection(int direction)
{
    constexpr int itemCount = 3;
    const int next = (static_cast<int>(selectedIndex) + direction + itemCount) % itemCount;
    selectedIndex = static_cast<std::size_t>(next);
    SoundManager::play(SoundEffect::Select);
    refreshMenuStyle();
}

void OptionState::adjustSelectedVolume(int direction)
{
    int* selectedVolume = nullptr;

    if (selectedIndex == 0)
    {
        selectedVolume = &GameSettings::BgmVolume;
    }
    else if (selectedIndex == 1)
    {
        selectedVolume = &GameSettings::SeVolume;
    }

    if (!selectedVolume)
    {
        return;
    }

    *selectedVolume = std::clamp(
        *selectedVolume + direction * GameSettings::VolumeStep,
        GameSettings::MinimumVolume,
        GameSettings::MaximumVolume);
    SoundManager::play(SoundEffect::Select);
    refreshMenuText();
}

void OptionState::refreshMenuText()
{
    if (menuItems.size() != 3)
    {
        return;
    }

    menuItems[0].setString(formatVolume("BGM Vol", GameSettings::BgmVolume));
    menuItems[1].setString(formatVolume("SE Vol", GameSettings::SeVolume));
    menuItems[2].setString("Quit");
}

void OptionState::refreshMenuStyle()
{
    for (std::size_t i = 0; i < menuItems.size(); ++i)
    {
        const bool selected = i == selectedIndex;
        const sf::Color selectedColor = confirmFlashActive
            ? ConfirmFlash::apply(sf::Color(255, 238, 238), pulseTime)
            : sf::Color(255, 238, 238);
        menuItems[i].setFillColor(selected ? selectedColor : sf::Color(112, 114, 120));
        menuItems[i].setOutlineColor(selected ? sf::Color(105, 0, 22) : sf::Color(28, 28, 34));
        menuItems[i].setOutlineThickness(selected ? 4.0f : 3.0f);
        menuItems[i].setScale(selected ? sf::Vector2f{ 1.05f, 1.05f } : sf::Vector2f{ 1.0f, 1.0f });
    }
}
