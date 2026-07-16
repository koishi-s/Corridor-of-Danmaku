#include "BreakEffectManager.h"

#include "../core/Constants.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>

namespace
{
    constexpr int FrameSize = 64;
    constexpr int ColumnCount = 4;
    constexpr int FrameCount = 8;
    constexpr float FrameDuration = 0.055f;
    constexpr float EffectDuration = FrameDuration * static_cast<float>(FrameCount);

    template <std::size_t Size>
    bool loadFirstExisting(sf::Texture& texture,
                           const std::array<std::filesystem::path, Size>& candidates)
    {
        for (const auto& path : candidates)
        {
            if (texture.loadFromFile(path))
            {
                texture.setSmooth(false);
                return true;
            }
        }

        return false;
    }
}

BreakEffectManager::BreakEffectManager()
    : texture()
    , hasTexture(false)
    , particles()
{
    loadTexture();
}

void BreakEffectManager::spawn(sf::Vector2f center,
                               float scale,
                               sf::Color tint,
                               float durationScale)
{
    if (!hasTexture)
    {
        return;
    }

    particles.reserve(particles.size() + 4);

    for (int i = 0; i < 4; ++i)
    {
        const float angle = static_cast<float>(i) * 1.5707963f + scale * 0.37f;
        const float speed = 28.0f + static_cast<float>(i % 2) * 18.0f;
        const float layerScale = scale * (0.82f + static_cast<float>(i) * 0.13f);

        Particle particle;
        particle.position = center;
        particle.velocity = { std::cos(angle) * speed, std::sin(angle) * speed };
        particle.age = -static_cast<float>(i) * 0.018f;
        particle.duration = (EffectDuration + 0.09f) * std::max(0.1f, durationScale);
        particle.scale = layerScale;
        particle.rotation = static_cast<float>(i) * 38.0f;
        particle.rotationSpeed = i % 2 == 0 ? 130.0f : -95.0f;
        particle.tint = tint;
        particles.push_back(particle);
    }
}

void BreakEffectManager::update(float dt)
{
    for (auto& particle : particles)
    {
        particle.age += dt;
        if (particle.age > 0.0f)
        {
            particle.position += particle.velocity * dt;
            particle.rotation += particle.rotationSpeed * dt;
        }
    }

    particles.erase(
        std::remove_if(particles.begin(), particles.end(),
            [](const Particle& particle)
            {
                return particle.age >= particle.duration;
            }),
        particles.end());
}

void BreakEffectManager::render(sf::RenderWindow& window) const
{
    if (!hasTexture || particles.empty())
    {
        return;
    }

    const sf::View previousView = window.getView();
    sf::View clippedView = previousView;
    const sf::FloatRect viewport = previousView.getViewport();
    clippedView.setScissor(sf::FloatRect(
        {
            viewport.position.x
                + viewport.size.x * Constants::PlayAreaLeft / Constants::WindowWidth,
            viewport.position.y
                + viewport.size.y * Constants::PlayAreaTop / Constants::WindowHeight
        },
        {
            viewport.size.x * Constants::PlayAreaWidth / Constants::WindowWidth,
            viewport.size.y * Constants::PlayAreaHeight / Constants::WindowHeight
        }));
    window.setView(clippedView);

    for (const auto& particle : particles)
    {
        if (particle.age < 0.0f)
        {
            continue;
        }

        const int frame = std::min(
            FrameCount - 1,
            static_cast<int>(particle.age / FrameDuration));
        const int column = frame % ColumnCount;
        const int row = frame / ColumnCount;
        const float fade = std::clamp(
            1.0f - particle.age / particle.duration,
            0.0f,
            1.0f);

        sf::Sprite sprite(texture);
        sprite.setTextureRect(sf::IntRect(
            { column * FrameSize, row * FrameSize },
            { FrameSize, FrameSize }));
        sprite.setOrigin({ FrameSize * 0.5f, FrameSize * 0.5f });
        sprite.setPosition(particle.position);
        sprite.setRotation(sf::degrees(particle.rotation));
        sprite.setScale({ particle.scale, particle.scale });

        sf::Color color = particle.tint;
        color.a = static_cast<std::uint8_t>(
            static_cast<float>(color.a) * fade);
        sprite.setColor(color);
        window.draw(sprite, sf::BlendAdd);
    }

    window.setView(previousView);
}

void BreakEffectManager::clear()
{
    particles.clear();
}

void BreakEffectManager::loadTexture()
{
    const std::array<std::filesystem::path, 3> candidates = {
        "assets/effect/etbreak.png",
        "Emu/assets/effect/etbreak.png",
        "../../Emu/assets/effect/etbreak.png"
    };

    hasTexture = loadFirstExisting(texture, candidates);
}
