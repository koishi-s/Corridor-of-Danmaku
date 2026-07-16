#include "PracticeState.h"

#include "../core/Constants.h"
#include "../core/GameMetrics.h"

#include <array>
#include <iomanip>
#include <sstream>

namespace
{
    constexpr std::size_t SampleColumnCount = 3;
    constexpr std::size_t SampleRowCount = 4;

    const std::array<BulletType, 12> SampleTypes = {
        BulletType::Laser,
        BulletType::Scale,
        BulletType::Ring,
        BulletType::SmallOrb,
        BulletType::Rice,
        BulletType::LightOrb,
        BulletType::Dot,
        BulletType::Star,
        BulletType::MediumOrb,
        BulletType::Knife,
        BulletType::Oval,
        BulletType::LargeOrb
    };

    std::size_t redColorIndex(BulletType type)
    {
        switch (type)
        {
        case BulletType::LargeOrb:
            return 0;
        case BulletType::Star:
        case BulletType::MediumOrb:
        case BulletType::Knife:
        case BulletType::Oval:
        case BulletType::LightOrb:
            return 1;
        default:
            return 2;
        }
    }
}

PracticeState::PracticeState()
    : GameState(StateID::Practice)
    , playArea({ Constants::PlayAreaWidth, Constants::PlayAreaHeight })
    , sidePanel({
          Constants::WindowWidth - Constants::PlayAreaWidth - Constants::PlayAreaLeft * 2.0f,
          Constants::WindowHeight })
    , font()
    , hasFont(false)
    , samples()
    , sampleNames{
          "Laser", "Scale", "Ring", "Small Orb",
          "Rice", "Light Orb", "Dot", "Star",
          "Medium Orb", "Knife", "Oval", "Large Orb" }
{
    playArea.setPosition({ Constants::PlayAreaLeft, Constants::PlayAreaTop });
    playArea.setFillColor(sf::Color(16, 18, 30));
    playArea.setOutlineColor(sf::Color(80, 92, 130));
    playArea.setOutlineThickness(2.0f);

    sidePanel.setPosition({
        Constants::PlayAreaLeft + Constants::PlayAreaWidth + Constants::PlayAreaLeft,
        0.0f });
    sidePanel.setFillColor(sf::Color(24, 24, 34));

    hasFont = font.openFromFile("C:/Windows/Fonts/consola.ttf");
    if (!hasFont)
    {
        hasFont = font.openFromFile("C:/Windows/Fonts/arial.ttf");
    }

    buildSamples();
}

std::optional<StateID> PracticeState::handleEvent(const sf::Event& event)
{
    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::X
            || key->code == sf::Keyboard::Key::Escape)
        {
            return StateID::Menu;
        }
    }

    return std::nullopt;
}

std::optional<StateID> PracticeState::update(float)
{
    // 样例弹保持静止，便于直接比较贴图大小与真实判定范围。
    return std::nullopt;
}

void PracticeState::render(sf::RenderWindow& window)
{
    window.clear(sf::Color(8, 10, 18));
    window.draw(playArea);
    window.draw(sidePanel);

    for (std::size_t i = 0; i < samples.size(); ++i)
    {
        renderSample(window, samples[i], i);
    }

    renderSidePanel(window);
}

void PracticeState::buildSamples()
{
    samples.clear();
    samples.reserve(SampleTypes.size());

    const float cellWidth = Constants::PlayAreaWidth
                          / static_cast<float>(SampleColumnCount);
    const float cellHeight = Constants::PlayAreaHeight
                           / static_cast<float>(SampleRowCount);

    for (std::size_t i = 0; i < SampleTypes.size(); ++i)
    {
        const std::size_t column = i % SampleColumnCount;
        const std::size_t row = i / SampleColumnCount;
        const sf::Vector2f position{
            Constants::PlayAreaLeft
                + (static_cast<float>(column) + 0.5f) * cellWidth,
            Constants::PlayAreaTop
                + (static_cast<float>(row) + 0.52f) * cellHeight
        };

        const float sampleScale = SampleTypes[i] == BulletType::Laser ? 0.55f : 2.0f;
        const sf::Vector2f sampleVelocity = SampleTypes[i] == BulletType::Laser
            ? sf::Vector2f{ 1.0f, 0.0f }
            : sf::Vector2f{ 0.0f, -1.0f };

        samples.emplace_back(
            SampleTypes[i],
            redColorIndex(SampleTypes[i]),
            position,
            sampleVelocity,
            sampleScale,
            false);
    }
}

void PracticeState::renderSample(sf::RenderWindow& window,
                                 const Bullet& bullet,
                                 std::size_t index) const
{
    const float cellWidth = Constants::PlayAreaWidth
                          / static_cast<float>(SampleColumnCount);
    const float cellHeight = Constants::PlayAreaHeight
                           / static_cast<float>(SampleRowCount);
    const std::size_t column = index % SampleColumnCount;
    const std::size_t row = index / SampleColumnCount;
    const float cellCenterX = Constants::PlayAreaLeft
                            + (static_cast<float>(column) + 0.5f) * cellWidth;
    const float cellTop = Constants::PlayAreaTop + static_cast<float>(row) * cellHeight;
    const float radius = bullet.collisionRadius();

    if (hasFont)
    {
        drawCenteredText(
            window,
            sampleNames[index],
            { cellCenterX, cellTop + 24.0f },
            22,
            sf::Color(225, 230, 242));
    }

    bullet.render(window);

    if (bullet.bulletType() == BulletType::Laser)
    {
        sf::RectangleShape hitbox({ 256.0f * 0.55f * 0.84f, 16.0f * 0.55f * 0.20f });
        hitbox.setOrigin({ hitbox.getSize().x * 0.5f, hitbox.getSize().y * 0.5f });
        hitbox.setPosition(bullet.position());
        hitbox.setFillColor(sf::Color::Transparent);
        hitbox.setOutlineColor(sf::Color(225, 228, 232, 210));
        hitbox.setOutlineThickness(2.0f);
        window.draw(hitbox);
        return;
    }

    // 浅灰白色圆环覆盖在弹图上方，仅标示实际撞弹范围。
    sf::CircleShape hitbox(radius);
    hitbox.setOrigin({ radius, radius });
    hitbox.setPosition(bullet.position());
    hitbox.setFillColor(sf::Color::Transparent);
    hitbox.setOutlineColor(sf::Color(225, 228, 232, 210));
    hitbox.setOutlineThickness(2.0f);
    window.draw(hitbox);
}

void PracticeState::renderSidePanel(sf::RenderWindow& window) const
{
    if (!hasFont)
    {
        return;
    }

    const float panelCenterX = Constants::PlayAreaLeft
                             + Constants::PlayAreaWidth
                             + Constants::PlayAreaLeft
                             + (Constants::WindowWidth
                                - Constants::PlayAreaWidth
                                - Constants::PlayAreaLeft * 2.0f) * 0.5f;

    drawCenteredText(window, "PRACTICE", { panelCenterX, 76.0f }, 38,
                     sf::Color(235, 240, 255));
    drawCenteredText(window, "BULLET GALLERY", { panelCenterX, 126.0f }, 22,
                     sf::Color(140, 195, 255));
    drawCenteredText(window, "12 TYPES", { panelCenterX, 190.0f }, 25,
                     sf::Color(255, 180, 205));
    drawCenteredText(window, "HITBOX", { panelCenterX, 252.0f }, 24,
                     sf::Color(225, 228, 232));

    sf::CircleShape legend(25.0f);
    legend.setOrigin({ 25.0f, 25.0f });
    legend.setPosition({ panelCenterX, 315.0f });
    legend.setFillColor(sf::Color::Transparent);
    legend.setOutlineColor(sf::Color(225, 228, 232, 210));
    legend.setOutlineThickness(2.0f);
    window.draw(legend);

    std::ostringstream fps;
    fps << "FPS " << std::fixed << std::setprecision(1) << GameMetrics::FramesPerSecond;
    drawCenteredText(window, fps.str(), { panelCenterX, 920.0f }, 21,
                     sf::Color(220, 224, 232));
}

void PracticeState::drawCenteredText(sf::RenderWindow& window,
                                     const std::string& content,
                                     sf::Vector2f position,
                                     unsigned int size,
                                     sf::Color color) const
{
    sf::Text text(font, content, size);
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({
        bounds.position.x + bounds.size.x * 0.5f,
        bounds.position.y + bounds.size.y * 0.5f
    });
    text.setPosition(position);
    text.setFillColor(color);
    window.draw(text);
}
