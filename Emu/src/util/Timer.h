#pragma once

class Timer
{
public:
    // 通用秒计时器，适用于敌人出场、射击间隔和阶段切换等逻辑。
    explicit Timer(float duration = 0.0f);

    void restart(float newDuration);
    void update(float dt);

    bool finished() const;
    float elapsed() const;
    float duration() const;

private:
    float elapsedTime;
    float targetDuration;
};
