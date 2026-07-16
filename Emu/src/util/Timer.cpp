#include "Timer.h"

Timer::Timer(float duration)
    : elapsedTime(0.0f)
    , targetDuration(duration)
{
}

void Timer::restart(float newDuration)
{
    elapsedTime = 0.0f;
    targetDuration = newDuration;
}

void Timer::update(float dt)
{
    elapsedTime += dt;
}

bool Timer::finished() const
{
    return elapsedTime >= targetDuration;
}

float Timer::elapsed() const
{
    return elapsedTime;
}

float Timer::duration() const
{
    return targetDuration;
}
