#pragma once

#include <SFML/Audio/Sound.hpp>

enum class SoundEffect
{
    Select,
    Confirm,
    Cancel,
    Pause,
    Item,
    LifeUp,
    BombUp,
    BombUse,
    OptionShot,
    Laser,
    PlayerDead,
    EnemyHit,
    EnemyBreak,
    CardGet,
    SpellStart,
    TimeoutWarning,
    BossFinalBreak,
    Invalid
};

class SoundManager
{
public:
    static void play(SoundEffect effect, float minimumInterval = 0.0f);
    static void update(float dt);
};
