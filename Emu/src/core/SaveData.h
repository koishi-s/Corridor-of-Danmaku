#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace SaveData
{
    constexpr std::size_t SpellCardCount = 5;

    struct SpellHistory
    {
        std::uint32_t captures = 0;
        std::uint32_t attempts = 0;
    };

    struct Data
    {
        double playTimeSeconds = 0.0;
        std::uint32_t clearCount = 0;
        std::uint32_t highScore = 0;
        std::array<SpellHistory, SpellCardCount> spellHistory{};
    };

    void load();
    void save();
    void addPlayTime(float dt);
    void addClear();
    std::uint32_t submitScore(std::uint32_t score);
    void recordSpellAttempt(std::size_t spellIndex);
    void recordSpellCapture(std::size_t spellIndex);
    const Data& data();
    SpellHistory spellHistory(std::size_t spellIndex);
    std::string historyText(std::size_t spellIndex);
}
