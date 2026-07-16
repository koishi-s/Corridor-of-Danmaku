#include "Random.h"

Random::Random()
    : engine(std::random_device{}())
{
}

int Random::rangeInt(int min, int max)
{
    std::uniform_int_distribution<int> distribution(min, max);
    return distribution(engine);
}

float Random::rangeFloat(float min, float max)
{
    std::uniform_real_distribution<float> distribution(min, max);
    return distribution(engine);
}
