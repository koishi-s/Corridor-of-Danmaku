#include "PlayDataState.h"

#include "../core/Constants.h"
#include "../core/SaveData.h"
#include "../core/SoundManager.h"
#include "../util/UIBackground.h"

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>

namespace
{
    sf::String spellCardName(std::size_t index)
    {
        switch (index)
        {
        case 0:
            return sf::String(U"\u5C0F\u5F39\u300C\u5BF8\u571F\u5E7B\u5EAD\u300D");
        case 1:
            return sf::String(U"\u9488\u7B26\u300C\u5341\u8292\u6D41\u7389\u300D");
        case 2:
            return sf::String(U"\u69CC\u7B26\u300C\u5927\u5C0F\u98A0\u5012\u4E4B\u68A6\u300D");
        case 3:
            return sf::String(U"\u69CC\u7B26\u300C\u5730\u5E95\u7684\u4E00\u5BF8\u56FD\u300D");
        case 4:
            return sf::String(U"\u300C\u6700\u540E\u7684\u4E00\u5BF8\u6CD5\u5E08\u300D");
        default:
            return {};
        }
    }
}

PlayDataState::PlayDataState()
    : GameState(StateID::PlayData)
    , font()
    , backgroundTexture()
    , hasFont(false)
    , hasBackgroundTexture(false)
    , texts()
{
    hasFont = font.openFromFile("C:/Windows/Fonts/msyh.ttc");
    if (!hasFont)
    {
        hasFont = font.openFromFile("C:/Windows/Fonts/simhei.ttf");
    }
    if (!hasFont)
    {
        hasFont = font.openFromFile("C:/Windows/Fonts/consola.ttf");
    }
    if (!hasFont)
    {
        hasFont = font.openFromFile("C:/Windows/Fonts/arial.ttf");
    }

    hasBackgroundTexture = UIBackground::loadFirstExisting(
        backgroundTexture,
        "background/title_bk01.png");
    rebuildText();
}

std::optional<StateID> PlayDataState::handleEvent(const sf::Event& event)
{
    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::X)
        {
            SoundManager::play(SoundEffect::Cancel);
            return StateID::Menu;
        }
    }

    return std::nullopt;
}

std::optional<StateID> PlayDataState::update(float)
{
    return std::nullopt;
}

void PlayDataState::render(sf::RenderWindow& window)
{
    window.clear(sf::Color::Black);
    if (hasBackgroundTexture)
    {
        UIBackground::drawCover(window, backgroundTexture, sf::Color(245, 245, 255, 230), 108);
    }

    for (const auto& text : texts)
    {
        window.draw(text);
    }
}

void PlayDataState::rebuildText()
{
    texts.clear();
    if (!hasFont)
    {
        return;
    }

    const SaveData::Data& save = SaveData::data();

    sf::Text title(font, "Play Data", 72);
    title.setPosition({ 120.0f, 54.0f });
    title.setFillColor(sf::Color(255, 245, 235));
    title.setOutlineColor(sf::Color(40, 24, 30));
    title.setOutlineThickness(3.0f);
    texts.push_back(title);

    sf::Text timeText(font, "Play Time   " + formatTime(save.playTimeSeconds), 34);
    timeText.setPosition({ 150.0f, 185.0f });
    timeText.setFillColor(sf::Color(230, 232, 238));
    texts.push_back(timeText);

    sf::Text highScoreText(font, "High Score  " + formatScore(save.highScore), 34);
    highScoreText.setPosition({ 150.0f, 235.0f });
    highScoreText.setFillColor(sf::Color(230, 232, 238));
    texts.push_back(highScoreText);

    sf::Text clearText(font, "Clear Count " + std::to_string(save.clearCount), 34);
    clearText.setPosition({ 150.0f, 285.0f });
    clearText.setFillColor(sf::Color(230, 232, 238));
    texts.push_back(clearText);

    sf::Text header(font, "Spell Card History", 40);
    header.setPosition({ 150.0f, 360.0f });
    header.setFillColor(sf::Color(255, 235, 250));
    header.setOutlineColor(sf::Color(65, 20, 70));
    header.setOutlineThickness(2.0f);
    texts.push_back(header);

    for (std::size_t i = 0; i < SaveData::SpellCardCount; ++i)
    {
        const sf::String line = spellCardName(i)
            + sf::String(U"    ")
            + sf::String(SaveData::historyText(i));

        sf::Text spellText(font, line, 28);
        spellText.setPosition({ 170.0f, 420.0f + static_cast<float>(i) * 42.0f });
        spellText.setFillColor(sf::Color(220, 224, 232));
        texts.push_back(spellText);
    }
}

std::string PlayDataState::formatTime(double seconds)
{
    const std::uint64_t total = static_cast<std::uint64_t>(std::max(0.0, seconds));
    const std::uint64_t hours = total / 3600;
    const std::uint64_t minutes = (total / 60) % 60;
    const std::uint64_t secs = total % 60;

    std::ostringstream stream;
    stream << hours << ":"
           << std::setw(2) << std::setfill('0') << minutes << ":"
           << std::setw(2) << std::setfill('0') << secs;
    return stream.str();
}

std::string PlayDataState::formatScore(std::uint32_t score)
{
    std::ostringstream stream;
    stream << std::setw(9) << std::setfill('0') << score;
    return stream.str();
}
