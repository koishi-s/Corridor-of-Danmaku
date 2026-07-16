#include "MenuState.h"

#include "../core/Constants.h"
#include "../core/GameSettings.h"
#include "../core/SoundManager.h"
#include "../util/ConfirmFlash.h"
#include "../util/UIBackground.h"

#include <algorithm>
#include <cmath>

std::size_t MenuState::rememberedSelection = 0;

MenuState::MenuState()
    : GameState(StateID::Menu)
    , menuFont()
    , backgroundTexture()
    , hasFont(false)
    , hasBackgroundTexture(false)
    , menuLabels{
        "Game Start",
        "Practice",
        "Play Data",
        "Music Room",
        "Option",
        "Manual",
        "Quit"
    }
    , selectedIndex(rememberedSelection)
    , background({ static_cast<float>(Constants::WindowWidth), static_cast<float>(Constants::WindowHeight) })
    , sunDisc(54.0f)
    , titleBand({ 650.0f, 120.0f })
    , pulseTime(0.0f)
    , confirmFlashActive(false)
    , pendingState(std::nullopt)
{
    // 优先使用等宽字体，找不到时回退到系统常用字体。
    hasFont = menuFont.openFromFile("C:/Windows/Fonts/consola.ttf");

    if (!hasFont)
    {
        hasFont = menuFont.openFromFile("C:/Windows/Fonts/arial.ttf");
    }

    buildBackground();
    buildMenuItems();
    refreshMenuStyle();
}

std::optional<StateID> MenuState::handleEvent(const sf::Event& event)
{
    if (confirmFlashActive)
    {
        return std::nullopt;
    }

    // 菜单使用离散按键事件，防止按住按键时每帧连续跳过多个选项。
    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::F1)
        {
            GameSettings::DevStartAtBoss = !GameSettings::DevStartAtBoss;
            SoundManager::play(SoundEffect::Select);
        }
        else if (key->code == sf::Keyboard::Key::Up)
        {
            moveSelection(-1);
        }
        else if (key->code == sf::Keyboard::Key::Down)
        {
            moveSelection(1);
        }
        else if (key->code == sf::Keyboard::Key::Z)
        {
            pendingState.reset();

            if (menuLabels[selectedIndex] == "Game Start")
            {
                pendingState = StateID::LoadingPlay;
            }
            else if (menuLabels[selectedIndex] == "Practice")
            {
                pendingState = StateID::LoadingPractice;
            }
            else if (menuLabels[selectedIndex] == "Play Data")
            {
                pendingState = StateID::PlayData;
            }
            else if (menuLabels[selectedIndex] == "Manual")
            {
                pendingState = StateID::Manual;
            }
            else if (menuLabels[selectedIndex] == "Music Room")
            {
                pendingState = StateID::MusicRoom;
            }
            else if (menuLabels[selectedIndex] == "Option")
            {
                pendingState = StateID::Option;
            }
            else if (menuLabels[selectedIndex] == "Quit")
            {
                pendingState = StateID::Exit;
            }

            // 即使功能尚未开放，按确认键也会给出两次闪烁反馈。
            SoundManager::play(SoundEffect::Confirm);
            confirmFlashActive = true;
            pulseTime = 0.0f;
            refreshMenuStyle();
        }
    }

    return std::nullopt;
}

std::optional<StateID> MenuState::update(float dt)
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

void MenuState::render(sf::RenderWindow& window)
{
    window.clear(sf::Color::Black);
    if (hasBackgroundTexture)
    {
        UIBackground::drawCover(window, backgroundTexture, sf::Color(245, 245, 255, 235), 72);
    }

    if (hasFont)
    {
        sf::Text shadow(menuFont, "Corridor", 98);
        shadow.setPosition({ 96.0f, 74.0f });
        shadow.setFillColor(sf::Color(18, 12, 32, 210));
        shadow.setOutlineColor(sf::Color(255, 150, 220, 120));
        shadow.setOutlineThickness(5.0f);
        window.draw(shadow);

        sf::Text title(menuFont, "Corridor", 98);
        title.setPosition({ 88.0f, 64.0f });
        title.setFillColor(sf::Color(255, 246, 252));
        title.setOutlineColor(sf::Color(84, 22, 82));
        title.setOutlineThickness(4.0f);
        window.draw(title);

        sf::Text subtitle(menuFont, "of Danmaku", 58);
        subtitle.setPosition({ 188.0f, 168.0f });
        subtitle.setFillColor(sf::Color(225, 238, 255));
        subtitle.setOutlineColor(sf::Color(28, 42, 92));
        subtitle.setOutlineThickness(3.0f);
        window.draw(subtitle);
    }

    for (const auto& item : menuItems)
    {
        window.draw(item);
    }
}

void MenuState::buildBackground()
{
    background.setPosition({ 0.0f, 0.0f });
    background.setFillColor(sf::Color::Black);
    hasBackgroundTexture = UIBackground::loadFirstExisting(
        backgroundTexture,
        "background/title_bk01.png");
}

void MenuState::buildMenuItems()
{
    // 字体加载失败时不创建文字，避免构造无有效字体的 Text 对象。
    if (!hasFont)
    {
        return;
    }

    constexpr float startX = 117.0f;
    constexpr float startY = 429.0f;
    constexpr float lineHeight = 64.0f;

    menuItems.clear();
    menuItems.reserve(menuLabels.size());

    for (std::size_t i = 0; i < menuLabels.size(); ++i)
    {
        sf::Text text(menuFont, menuLabels[i], 51);
        text.setPosition({ startX, startY + static_cast<float>(i) * lineHeight });
        text.setFillColor(sf::Color(135, 135, 140));
        text.setOutlineColor(sf::Color(25, 25, 35));
        text.setOutlineThickness(3.0f);
        menuItems.push_back(text);
    }
}

void MenuState::moveSelection(int direction)
{
    const int size = static_cast<int>(menuLabels.size());
    // 加上 size 后再取模，使首尾选项之间可以循环切换。
    const int next = (static_cast<int>(selectedIndex) + direction + size) % size;
    selectedIndex = static_cast<std::size_t>(next);
    rememberedSelection = selectedIndex;

    SoundManager::play(SoundEffect::Select);
    refreshMenuStyle();
}

void MenuState::refreshMenuStyle()
{
    for (std::size_t i = 0; i < menuItems.size(); ++i)
    {
        // 选中项使用更亮的颜色和轻微放大来强化视觉反馈。
        const bool selected = i == selectedIndex;
        const sf::Color selectedColor = confirmFlashActive
            ? ConfirmFlash::apply(sf::Color(255, 238, 238), pulseTime)
            : sf::Color(255, 238, 238);
        menuItems[i].setFillColor(selected ? selectedColor : sf::Color(110, 112, 118));
        menuItems[i].setOutlineColor(selected ? sf::Color(100, 0, 20) : sf::Color(30, 30, 38));
        menuItems[i].setOutlineThickness(selected ? 4.0f : 3.0f);
        menuItems[i].setScale(selected ? sf::Vector2f{ 1.05f, 1.05f } : sf::Vector2f{ 1.0f, 1.0f });
    }
}
