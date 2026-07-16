#include "MusicRoomState.h"

#include "../core/GameSettings.h"
#include "../core/SoundManager.h"
#include "../util/UIBackground.h"

#include <array>
#include <filesystem>
#include <iostream>

MusicRoomState::MusicRoomState()
    : GameState(StateID::MusicRoom)
    , roomFont()
    , backgroundTexture()
    , hasFont(false)
    , hasBackgroundTexture(false)
    , selectedIndex(0)
    , playingIndex(std::nullopt)
    , trackFiles{ "title.ogg", "stage.ogg", "boss.ogg", "ending.ogg" }
    , trackLabels{
        sf::String(U"No.1 Title"),
        sf::String(U"No.2 Stage"),
        sf::String(U"No.3 Boss"),
        sf::String(U"No.4 Ending")
    }
{
    GameSettings::MusicRoomTrackActive = false;

    hasFont = roomFont.openFromFile("C:/Windows/Fonts/msyh.ttc");

    if (!hasFont)
    {
        hasFont = roomFont.openFromFile("C:/Windows/Fonts/simhei.ttf");
    }

    hasBackgroundTexture = UIBackground::loadFirstExisting(
        backgroundTexture,
        "background/title_bk01.png");
    buildMenuItems();
}

MusicRoomState::~MusicRoomState()
{
    previewMusic.stop();
    GameSettings::MusicRoomTrackActive = false;
}

std::optional<StateID> MusicRoomState::handleEvent(const sf::Event& event)
{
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
        else if (key->code == sf::Keyboard::Key::Z)
        {
            playSelectedTrack();
        }
        else if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::X)
        {
            SoundManager::play(SoundEffect::Cancel);
            return StateID::Menu;
        }
    }

    return std::nullopt;
}

std::optional<StateID> MusicRoomState::update(float)
{
    previewMusic.setVolume(static_cast<float>(GameSettings::BgmVolume));
    return std::nullopt;
}

void MusicRoomState::render(sf::RenderWindow& window)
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

void MusicRoomState::buildMenuItems()
{
    if (!hasFont)
    {
        return;
    }

    sf::Text title(roomFont, "Music Room", 68);
    title.setPosition({ 445.0f, 45.0f });
    title.setFillColor(sf::Color(255, 245, 235));
    title.setOutlineColor(sf::Color(70, 0, 20));
    title.setOutlineThickness(2.0f);
    headingItems.push_back(title);

    constexpr float startX = 180.0f;
    constexpr float startY = 280.0f;
    constexpr float lineHeight = 115.0f;

    menuItems.reserve(trackLabels.size());

    for (std::size_t i = 0; i < trackLabels.size(); ++i)
    {
        sf::Text text(roomFont, trackLabels[i], 44);
        text.setPosition({ startX, startY + static_cast<float>(i) * lineHeight });
        text.setFillColor(sf::Color(112, 114, 120));
        text.setOutlineColor(sf::Color(25, 25, 32));
        text.setOutlineThickness(3.0f);
        menuItems.push_back(text);
    }

    refreshMenuStyle();
}

void MusicRoomState::moveSelection(int direction)
{
    const int size = static_cast<int>(menuItems.size());

    if (size == 0)
    {
        return;
    }

    const int next = (static_cast<int>(selectedIndex) + direction + size) % size;
    selectedIndex = static_cast<std::size_t>(next);
    SoundManager::play(SoundEffect::Select);
    refreshMenuStyle();
}

void MusicRoomState::playSelectedTrack()
{
    if (selectedIndex >= trackFiles.size())
    {
        SoundManager::play(SoundEffect::Invalid);
        return;
    }

    SoundManager::play(SoundEffect::Confirm);
    const std::filesystem::path filename = trackFiles[selectedIndex];
    const std::array<std::filesystem::path, 3> candidates = {
        std::filesystem::path("assets/bgm") / filename,
        std::filesystem::path("Emu/assets/bgm") / filename,
        std::filesystem::path("../../Emu/assets/bgm") / filename
    };

    for (const auto& path : candidates)
    {
        if (!previewMusic.openFromFile(path))
        {
            continue;
        }

        previewMusic.setLooping(true);
        previewMusic.setVolume(static_cast<float>(GameSettings::BgmVolume));
        previewMusic.play();
        playingIndex = selectedIndex;
        GameSettings::MusicRoomTrackActive = true;
        refreshMenuStyle();
        return;
    }

    std::cerr << "Failed to load Music Room track: " << filename.string() << '\n';
}

void MusicRoomState::refreshMenuStyle()
{
    for (std::size_t i = 0; i < menuItems.size(); ++i)
    {
        const bool selected = i == selectedIndex;
        const bool playing = playingIndex && *playingIndex == i;

        menuItems[i].setFillColor(selected ? sf::Color(255, 238, 238)
                                           : playing ? sf::Color(242, 198, 126)
                                                     : sf::Color(112, 114, 120));
        menuItems[i].setOutlineColor(selected ? sf::Color(105, 0, 22) : sf::Color(25, 25, 32));
        menuItems[i].setOutlineThickness(selected ? 4.0f : 3.0f);
        menuItems[i].setScale(selected ? sf::Vector2f{ 1.05f, 1.05f } : sf::Vector2f{ 1.0f, 1.0f });
    }
}
