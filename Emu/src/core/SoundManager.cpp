#include "SoundManager.h"

#include "GameSettings.h"

#include <SFML/Audio/SoundBuffer.hpp>
#include <SFML/Audio/SoundSource.hpp>

#include <algorithm>
#include <array>
#include <filesystem>
#include <list>
#include <string>
#include <unordered_map>
#include <utility>

namespace
{
    std::unordered_map<int, sf::SoundBuffer> buffers;
    std::unordered_map<int, float> cooldowns;

    struct ActiveSound
    {
        sf::Sound sound;
        float volumeScale;
    };

    std::list<ActiveSound> activeSounds;

    std::string filenameFor(SoundEffect effect)
    {
        switch (effect)
        {
        case SoundEffect::Select:
            return "se_select00.wav";
        case SoundEffect::Confirm:
            return "se_ok00.wav";
        case SoundEffect::Cancel:
            return "se_cancel00.wav";
        case SoundEffect::Pause:
            return "se_pause.wav";
        case SoundEffect::Item:
            return "se_item00.wav";
        case SoundEffect::LifeUp:
            return "se_bonus4.wav";
        case SoundEffect::BombUp:
            return "se_bonus2.wav";
        case SoundEffect::BombUse:
            return "se_nep00.wav";
        case SoundEffect::OptionShot:
            return "se_tan02.wav";
        case SoundEffect::Laser:
            return "se_tan03.wav";
        case SoundEffect::PlayerDead:
            return "se_pldead00.wav";
        case SoundEffect::EnemyHit:
            return "se_damage00.wav";
        case SoundEffect::EnemyBreak:
            return "se_etbreak.wav";
        case SoundEffect::CardGet:
            return "se_cardget.wav";
        case SoundEffect::SpellStart:
            return "se_big.wav";
        case SoundEffect::TimeoutWarning:
            return "se_timeout2.wav";
        case SoundEffect::BossFinalBreak:
            return "se_etbreak.wav";
        case SoundEffect::Invalid:
            return "se_invalid.wav";
        }

        return "";
    }

    float volumeScaleFor(SoundEffect effect)
    {
        switch (effect)
        {
        case SoundEffect::OptionShot:
        case SoundEffect::Laser:
        case SoundEffect::EnemyHit:
            return 0.1f;
        default:
            return 1.0f;
        }
    }

    float pitchScaleFor(SoundEffect effect)
    {
        return effect == SoundEffect::BossFinalBreak ? 0.72f : 1.0f;
    }

    sf::SoundBuffer* loadBuffer(SoundEffect effect)
    {
        const int key = static_cast<int>(effect);
        if (auto found = buffers.find(key); found != buffers.end())
        {
            return &found->second;
        }

        const std::string filename = filenameFor(effect);
        if (filename.empty())
        {
            return nullptr;
        }

        sf::SoundBuffer buffer;
        const std::array<std::filesystem::path, 3> candidates = {
            std::filesystem::path("assets/sound") / filename,
            std::filesystem::path("Emu/assets/sound") / filename,
            std::filesystem::path("../../Emu/assets/sound") / filename
        };

        for (const auto& path : candidates)
        {
            if (buffer.loadFromFile(path))
            {
                auto [it, inserted] = buffers.emplace(key, std::move(buffer));
                return &it->second;
            }
        }

        return nullptr;
    }
}

void SoundManager::play(SoundEffect effect, float minimumInterval)
{
    if (GameSettings::SeVolume <= 0)
    {
        return;
    }

    const int key = static_cast<int>(effect);
    if (minimumInterval > 0.0f)
    {
        if (auto found = cooldowns.find(key); found != cooldowns.end() && found->second > 0.0f)
        {
            return;
        }

        cooldowns[key] = minimumInterval;
    }

    sf::SoundBuffer* buffer = loadBuffer(effect);
    if (!buffer)
    {
        return;
    }

    activeSounds.push_back({ sf::Sound(*buffer), volumeScaleFor(effect) });
    ActiveSound& active = activeSounds.back();
    sf::Sound& sound = active.sound;
    sound.setVolume(static_cast<float>(GameSettings::SeVolume) * active.volumeScale);
    sound.setPitch(pitchScaleFor(effect));
    sound.play();
}

void SoundManager::update(float dt)
{
    for (auto& [key, time] : cooldowns)
    {
        time = std::max(0.0f, time - dt);
    }

    activeSounds.remove_if([](const ActiveSound& active)
    {
        return active.sound.getStatus() == sf::SoundSource::Status::Stopped;
    });

    for (auto& active : activeSounds)
    {
        active.sound.setVolume(static_cast<float>(GameSettings::SeVolume) * active.volumeScale);
    }
}
