#include "SaveData.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

namespace
{
    constexpr const char* SavePath = "save.dat";
    SaveData::Data currentData;
    bool loaded = false;
    float saveTimer = 0.0f;

    std::string cappedCount(std::uint32_t value)
    {
        return value >= 99 ? "99+" : (value < 10 ? "0" + std::to_string(value) : std::to_string(value));
    }

    void ensureLoaded()
    {
        if (!loaded)
        {
            SaveData::load();
        }
    }
}

void SaveData::load()
{
    currentData = Data{};
    loaded = true;

    std::ifstream input(SavePath);
    if (!input)
    {
        save();
        return;
    }

    std::string line;
    while (std::getline(input, line))
    {
        const std::size_t equal = line.find('=');
        if (equal == std::string::npos)
        {
            continue;
        }

        const std::string key = line.substr(0, equal);
        const std::string value = line.substr(equal + 1);
        try
        {
            if (key == "play_time_seconds")
            {
                currentData.playTimeSeconds = std::max(0.0, std::stod(value));
            }
            else if (key == "clear_count")
            {
                currentData.clearCount = static_cast<std::uint32_t>(std::max(0, std::stoi(value)));
            }
            else if (key == "high_score")
            {
                currentData.highScore = static_cast<std::uint32_t>(std::max(0, std::stoi(value)));
            }
            else
            {
                for (std::size_t i = 0; i < SpellCardCount; ++i)
                {
                    const std::string prefix = "spell" + std::to_string(i + 1);
                    if (key == prefix + "_captures")
                    {
                        currentData.spellHistory[i].captures =
                            static_cast<std::uint32_t>(std::max(0, std::stoi(value)));
                    }
                    else if (key == prefix + "_attempts")
                    {
                        currentData.spellHistory[i].attempts =
                            static_cast<std::uint32_t>(std::max(0, std::stoi(value)));
                    }
                }
            }
        }
        catch (...)
        {
            // Bad save values are ignored and rewritten by the next save.
        }
    }

    save();
}

void SaveData::save()
{
    loaded = true;

    std::ofstream output(SavePath, std::ios::trunc);
    if (!output)
    {
        return;
    }

    output << "version=2\n";
    output << "play_time_seconds=" << std::fixed << std::setprecision(2)
           << currentData.playTimeSeconds << "\n";
    output << "clear_count=" << currentData.clearCount << "\n";
    output << "high_score=" << currentData.highScore << "\n";
    for (std::size_t i = 0; i < SpellCardCount; ++i)
    {
        output << "spell" << (i + 1) << "_captures="
               << currentData.spellHistory[i].captures << "\n";
        output << "spell" << (i + 1) << "_attempts="
               << currentData.spellHistory[i].attempts << "\n";
    }
}

void SaveData::addPlayTime(float dt)
{
    ensureLoaded();
    if (dt <= 0.0f)
    {
        return;
    }

    currentData.playTimeSeconds += dt;
    saveTimer += dt;
    if (saveTimer >= 5.0f)
    {
        saveTimer = 0.0f;
        save();
    }
}

void SaveData::addClear()
{
    ensureLoaded();
    ++currentData.clearCount;
    save();
}

std::uint32_t SaveData::submitScore(std::uint32_t score)
{
    ensureLoaded();
    if (score > currentData.highScore)
    {
        currentData.highScore = score;
        save();
    }

    return currentData.highScore;
}

void SaveData::recordSpellAttempt(std::size_t spellIndex)
{
    ensureLoaded();
    if (spellIndex >= SpellCardCount)
    {
        return;
    }

    ++currentData.spellHistory[spellIndex].attempts;
    save();
}

void SaveData::recordSpellCapture(std::size_t spellIndex)
{
    ensureLoaded();
    if (spellIndex >= SpellCardCount)
    {
        return;
    }

    ++currentData.spellHistory[spellIndex].captures;
    save();
}

const SaveData::Data& SaveData::data()
{
    ensureLoaded();
    return currentData;
}

SaveData::SpellHistory SaveData::spellHistory(std::size_t spellIndex)
{
    ensureLoaded();
    if (spellIndex >= SpellCardCount)
    {
        return {};
    }

    return currentData.spellHistory[spellIndex];
}

std::string SaveData::historyText(std::size_t spellIndex)
{
    const SpellHistory history = spellHistory(spellIndex);
    if (history.captures >= 99 && history.attempts >= 99)
    {
        return "Master";
    }

    return cappedCount(history.captures) + "/" + cappedCount(history.attempts);
}
