#include "PauseState.h"

#include "../core/Constants.h"
#include "../core/SoundManager.h"
#include "../util/ConfirmFlash.h"

PauseState::PauseState()
    : GameState(StateID::Pause)
    , hasFont(false)
    , selectedIndex(0)
    , pulseTime(0.0f)
    , confirmFlashActive(false)
    , pendingState(std::nullopt)
    , dimLayer({ Constants::PlayAreaWidth, Constants::PlayAreaHeight })
{
    // 暂停界面包含中文，优先使用微软雅黑并以黑体作为备用字体。
    hasFont = pauseFont.openFromFile("C:/Windows/Fonts/msyh.ttc");

    if (!hasFont)
    {
        hasFont = pauseFont.openFromFile("C:/Windows/Fonts/simhei.ttf");
    }

    dimLayer.setPosition({ Constants::PlayAreaLeft, Constants::PlayAreaTop });
    dimLayer.setFillColor(sf::Color(8, 12, 16, 175));

    SoundManager::play(SoundEffect::Pause);
    buildMenuItems();
}

std::optional<StateID> PauseState::handleEvent(const sf::Event& event)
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
        else if (key->code == sf::Keyboard::Key::Z)
        {
            SoundManager::play(SoundEffect::Confirm);
            pendingState = confirmSelection();
            confirmFlashActive = true;
            pulseTime = 0.0f;
            refreshMenuStyle();
        }
        else if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::X)
        {
            // 再次按暂停键或取消键时直接解除暂停。
            SoundManager::play(SoundEffect::Cancel);
            return StateID::Play;
        }
    }

    return std::nullopt;
}

std::optional<StateID> PauseState::update(float dt)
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

void PauseState::render(sf::RenderWindow& window)
{
    // 不清空窗口，让状态管理器先绘制被冻结的游戏画面。
    window.draw(dimLayer);

    for (const auto& heading : headingItems)
    {
        window.draw(heading);
    }

    for (const auto& item : menuItems)
    {
        window.draw(item);
    }
}

void PauseState::buildMenuItems()
{
    if (!hasFont)
    {
        return;
    }

    sf::Text title(pauseFont, sf::String(U"游戏暂停"), 48);
    title.setPosition({ 135.0f, 300.0f });
    title.setFillColor(sf::Color(255, 245, 235));
    title.setOutlineColor(sf::Color(70, 0, 20));
    title.setOutlineThickness(2.0f);
    headingItems.push_back(title);

    const std::vector<sf::String> labels = {
        sf::String(U"解除暂停"),
        sf::String(U"回到标题界面"),
        sf::String(U"从头重新开始")
    };

    constexpr float startX = 155.0f;
    constexpr float startY = 430.0f;
    constexpr float lineHeight = 88.0f;

    menuItems.reserve(labels.size());

    for (std::size_t i = 0; i < labels.size(); ++i)
    {
        sf::Text text(pauseFont, labels[i], 42);
        text.setPosition({ startX, startY + static_cast<float>(i) * lineHeight });
        text.setFillColor(sf::Color(120, 122, 126));
        text.setOutlineColor(sf::Color(25, 25, 32));
        text.setOutlineThickness(3.0f);
        menuItems.push_back(text);
    }

    refreshMenuStyle();
}

void PauseState::moveSelection(int direction)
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

void PauseState::refreshMenuStyle()
{
    for (std::size_t i = 0; i < menuItems.size(); ++i)
    {
        const bool selected = i == selectedIndex;
        const sf::Color selectedColor = confirmFlashActive
            ? ConfirmFlash::apply(sf::Color(255, 220, 220), pulseTime)
            : sf::Color(255, 220, 220);
        menuItems[i].setFillColor(selected ? selectedColor : sf::Color(112, 114, 120));
        menuItems[i].setOutlineColor(selected ? sf::Color(105, 0, 22) : sf::Color(25, 25, 32));
        menuItems[i].setOutlineThickness(selected ? 4.0f : 3.0f);
        menuItems[i].setScale(selected ? sf::Vector2f{ 1.05f, 1.05f } : sf::Vector2f{ 1.0f, 1.0f });
    }
}

std::optional<StateID> PauseState::confirmSelection() const
{
    switch (selectedIndex)
    {
    case 0:
        return StateID::Play;
    case 1:
        return StateID::Menu;
    case 2:
        return StateID::LoadingPlay;
    default:
        return std::nullopt;
    }
}
