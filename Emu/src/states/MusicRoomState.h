#pragma once

#include "../core/GameState.h"

#include <SFML/Audio/Music.hpp>
#include <SFML/Graphics.hpp>

#include <array>
#include <optional>
#include <string>
#include <vector>

// 音乐室提供四首 BGM 的选择和即时试听功能。
class MusicRoomState : public GameState
{
public:
    MusicRoomState();
    ~MusicRoomState() override;

    std::optional<StateID> handleEvent(const sf::Event& event) override;
    std::optional<StateID> update(float dt) override;
    void render(sf::RenderWindow& window) override;

private:
    void buildMenuItems();
    void moveSelection(int direction);
    void playSelectedTrack();
    void refreshMenuStyle();

    sf::Font roomFont;
    sf::Texture backgroundTexture;
    bool hasFont;
    bool hasBackgroundTexture;
    std::size_t selectedIndex;
    std::optional<std::size_t> playingIndex;

    const std::array<std::string, 4> trackFiles;
    std::vector<sf::String> trackLabels;
    std::vector<sf::Text> headingItems;
    std::vector<sf::Text> menuItems;
    sf::Music previewMusic;
};
