#include "GameOverState.h"

#include "../core/Constants.h"
#include "../core/SoundManager.h"
#include "../util/ConfirmFlash.h"

GameOverState::GameOverState()
    : GameState(StateID::GameOver)
    , hasFont(false)
    , selectedIndex(0)
    , confirmTime(0.0f)
    , confirmFlashActive(false)
    , pendingState(std::nullopt)
    , dimLayer({ Constants::PlayAreaWidth, Constants::PlayAreaHeight })
{
    // 结算界面包含中文，优先使用微软雅黑并以黑体作为备用字体。
    hasFont = gameOverFont.openFromFile("C:/Windows/Fonts/msyh.ttc");

    if (!hasFont)
    {
        hasFont = gameOverFont.openFromFile("C:/Windows/Fonts/simhei.ttf");
    }

    dimLayer.setPosition({ Constants::PlayAreaLeft, Constants::PlayAreaTop });
    dimLayer.setFillColor(sf::Color(18, 8, 12, 185));
    buildMenuItems();
}

std::optional<StateID> GameOverState::handleEvent(const sf::Event& event)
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
            pendingState = selectedDestination();
            confirmFlashActive = true;
            confirmTime = 0.0f;
            refreshMenuStyle();
        }
    }

    return std::nullopt;
}

std::optional<StateID> GameOverState::update(float dt)
{
    if (confirmFlashActive)
    {
        confirmTime += dt;
        refreshMenuStyle();

        if (confirmTime >= ConfirmFlash::Duration)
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

void GameOverState::render(sf::RenderWindow& window)
{
    // 不清空窗口，让状态管理器保留玩家死亡时的最后一帧。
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

void GameOverState::buildMenuItems()
{
    if (!hasFont)
    {
        return;
    }

    sf::Text title(gameOverFont, sf::String(U"满身疮痍"), 50);
    title.setPosition({ 135.0f, 300.0f });
    title.setFillColor(sf::Color(255, 235, 235));
    title.setOutlineColor(sf::Color(95, 0, 20));
    title.setOutlineThickness(2.0f);
    headingItems.push_back(title);

    const std::vector<sf::String> labels = {
        sf::String(U"再挑战"),
        sf::String(U"回到标题界面"),
        sf::String(U"从头重新开始")
    };

    constexpr float startX = 155.0f;
    constexpr float startY = 430.0f;
    constexpr float lineHeight = 88.0f;

    menuItems.reserve(labels.size());

    for (std::size_t i = 0; i < labels.size(); ++i)
    {
        sf::Text text(gameOverFont, labels[i], 42);
        text.setPosition({ startX, startY + static_cast<float>(i) * lineHeight });
        text.setFillColor(sf::Color(112, 114, 120));
        text.setOutlineColor(sf::Color(25, 20, 28));
        text.setOutlineThickness(3.0f);
        menuItems.push_back(text);
    }

    refreshMenuStyle();
}

void GameOverState::moveSelection(int direction)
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

void GameOverState::refreshMenuStyle()
{
    for (std::size_t i = 0; i < menuItems.size(); ++i)
    {
        const bool selected = i == selectedIndex;
        const sf::Color selectedColor = confirmFlashActive
            ? ConfirmFlash::apply(sf::Color(255, 215, 220), confirmTime)
            : sf::Color(255, 215, 220);

        menuItems[i].setFillColor(selected ? selectedColor : sf::Color(112, 114, 120));
        menuItems[i].setOutlineColor(selected ? sf::Color(110, 0, 24) : sf::Color(25, 20, 28));
        menuItems[i].setOutlineThickness(selected ? 4.0f : 3.0f);
        menuItems[i].setScale(selected ? sf::Vector2f{ 1.05f, 1.05f } : sf::Vector2f{ 1.0f, 1.0f });
    }
}

std::optional<StateID> GameOverState::selectedDestination() const
{
    switch (selectedIndex)
    {
    case 0:
        // 当前只有一个关卡，再挑战会立即创建新的本关实例。
        return StateID::Play;
    case 1:
        return StateID::Menu;
    case 2:
        return StateID::LoadingPlay;
    default:
        return std::nullopt;
    }
}
