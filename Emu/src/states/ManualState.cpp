#include "ManualState.h"

#include "../core/SoundManager.h"
#include "../util/ConfirmFlash.h"
#include "../util/UIBackground.h"

ManualState::ManualState()
    : GameState(StateID::Manual)
    , manualFont()
    , backgroundTexture()
    , hasFont(false)
    , hasBackgroundTexture(false)
    , showingContent(false)
    , selectedIndex(0)
    , pulseTime(0.0f)
    , confirmFlashActive(false)
    , sectionLabels{
        sf::String(U"1. 游戏进行方式"),
        sf::String(U"2. 操作方法"),
        sf::String(U"3. 游戏界面"),
        sf::String(U"4. 道具")
    }
{
    // 微软雅黑能够完整显示本页使用的中英文字符，黑体作为备用字体。
    hasFont = manualFont.openFromFile("C:/Windows/Fonts/msyh.ttc");

    if (!hasFont)
    {
        hasFont = manualFont.openFromFile("C:/Windows/Fonts/simhei.ttf");
    }

    hasBackgroundTexture = UIBackground::loadFirstExisting(
        backgroundTexture,
        "background/title_bk01.png");
    buildIndex();
}

std::optional<StateID> ManualState::handleEvent(const sf::Event& event)
{
    if (confirmFlashActive)
    {
        return std::nullopt;
    }

    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (showingContent)
        {
            // 内容页按取消键返回 Manual 目录，而不是直接退出到主菜单。
            if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::X)
            {
                showingContent = false;
                buildIndex();
            }

            return std::nullopt;
        }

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

std::optional<StateID> ManualState::update(float dt)
{
    if (!showingContent)
    {
        if (confirmFlashActive)
        {
            pulseTime += dt;
            refreshMenuStyle();

            if (pulseTime >= ConfirmFlash::Duration)
            {
                confirmFlashActive = false;
                showingContent = true;
                buildContent(selectedIndex);
            }
        }
    }

    return std::nullopt;
}

void ManualState::render(sf::RenderWindow& window)
{
    // 目前只绘制纯黑底色，后续可直接在这里替换为背景图片。
    window.clear(sf::Color::Black);

    if (hasBackgroundTexture)
    {
        UIBackground::drawCover(window, backgroundTexture, sf::Color(245, 245, 255, 230), 102);
    }

    for (const auto& text : displayItems)
    {
        window.draw(text);
    }

    for (const auto& item : menuItems)
    {
        window.draw(item);
    }
}

void ManualState::buildIndex()
{
    displayItems.clear();
    menuItems.clear();

    if (!hasFont)
    {
        return;
    }

    addDisplayText(sf::String(U"Manual"), 72, { 510.0f, 35.0f },
                   sf::Color(255, 245, 235), true);

    constexpr float startX = 270.0f;
    constexpr float startY = 250.0f;
    constexpr float lineHeight = 112.0f;

    menuItems.reserve(sectionLabels.size());

    for (std::size_t i = 0; i < sectionLabels.size(); ++i)
    {
        sf::Text text(manualFont, sectionLabels[i], 46);
        text.setPosition({ startX, startY + static_cast<float>(i) * lineHeight });
        text.setFillColor(sf::Color(120, 122, 126));
        text.setOutlineColor(sf::Color(28, 28, 34));
        text.setOutlineThickness(3.0f);
        menuItems.push_back(text);
    }
    refreshMenuStyle();
}

void ManualState::buildContent(std::size_t sectionIndex)
{
    displayItems.clear();
    menuItems.clear();

    if (!hasFont || sectionIndex >= sectionLabels.size())
    {
        return;
    }

    addDisplayText(sf::String(U"Manual"), 72, { 510.0f, 35.0f },
        sf::Color(255, 245, 235), true);
    addDisplayText(sf::String(U"游戏说明"), 25, { 590.0f, 116.0f },
        sf::Color(205, 198, 190));

    const sf::Color bodyColor(232, 232, 226);

    switch (sectionIndex)
    {
    case 0:
        addDisplayText(sf::String(
            U"这是个要不断回避敌人的弹幕，同时将敌人击破的游戏。\n"
            U"在关卡最后有一个 BOSS，将其搞定，就可以过关。\n"
            U"没错，只要不被打中就好了。"),
            30, { 155.0f, 265.0f }, bodyColor);
        break;

    case 1:
        addDisplayText(sf::String(
            U"上下左右                         操纵自己方向\n"
            U"SHOT 键（Z 键）                  射击\n"
            U"SPECIAL（X 键）                  发动符卡（有回数限制）\n"
            U"SLOW 键（Shift 键）              低速移动\n"
            U"PAUSE 键（Esc 键）               暂停\n"
            U"窗口、全屏模式切换               Alt + Enter"),
            27, { 155.0f, 245.0f }, bodyColor);
        break;

    case 2:
        addDisplayText(sf::String(
            U"剩余人数    可以 MISS 的次数。\n"
            U"              每到达一定分数就能增加一个剩余人数。\n\n"
            U"符卡        可以发动符卡的次数。\n"
            U"             关卡中会额外奖励一定的次数。\n\n"
            U"擦弹        擦过敌弹的次数。"),
            29, { 155.0f, 245.0f }, bodyColor);
        break;

    case 3:
        addDisplayText(sf::String(
            U"蓝点        得分道具。\n"
            U"             越在画面上方收集，分数越高。\n\n"
            U"绿点        消除敌弹，或低速移动射击命中敌人后\n"
            U"             出现的圆形道具。\n"
            U"             会进行自动回收。"),
            29, { 155.0f, 245.0f }, bodyColor);
        break;

    default:
        break;
    }
}

void ManualState::moveSelection(int direction)
{
    const int size = static_cast<int>(sectionLabels.size());
    const int next = (static_cast<int>(selectedIndex) + direction + size) % size;
    selectedIndex = static_cast<std::size_t>(next);
    SoundManager::play(SoundEffect::Select);
    refreshMenuStyle();
}

void ManualState::refreshMenuStyle()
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

void ManualState::addDisplayText(const sf::String& content, unsigned int size,
                                 sf::Vector2f position, sf::Color color, bool emphasized)
{
    sf::Text text(manualFont, content, size);
    text.setPosition(position);
    text.setFillColor(color);
    text.setLineSpacing(1.22f);

    if (emphasized)
    {
        text.setOutlineColor(sf::Color(35, 18, 22));
        text.setOutlineThickness(1.5f);
    }

    displayItems.push_back(text);
}
