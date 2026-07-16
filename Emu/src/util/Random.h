#pragma once

#include <random>

class Random
{
public:
    // 两种范围接口的最小值和最大值都由调用者指定。
    Random();

    int rangeInt(int min, int max);
    float rangeFloat(float min, float max);

private:
    std::mt19937 engine;
};
