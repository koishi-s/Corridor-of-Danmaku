#pragma once

namespace Constants
{
    // 游戏窗口采用 4:3 画面，逻辑更新频率固定为每秒 60 次。
    constexpr unsigned WindowWidth = 1280;
    constexpr unsigned WindowHeight = 960;
    constexpr unsigned TargetFPS = 60;
    constexpr float FixedDeltaTime = 1.0f / static_cast<float>(TargetFPS);

    // 实际弹幕战斗区域，右侧剩余空间用于分数、残机等信息面板。
    constexpr float PlayAreaLeft = 43.0f;
    constexpr float PlayAreaTop = 21.0f;
    constexpr float PlayAreaWidth = 853.0f;
    constexpr float PlayAreaHeight = 918.0f;
}
