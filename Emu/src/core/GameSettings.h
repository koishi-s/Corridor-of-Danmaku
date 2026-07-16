#pragma once

namespace GameSettings
{
    // 音量以百分比保存，并在所有游戏状态之间共享。
    inline int BgmVolume = 100;
    inline int SeVolume = 80;

    // Music Room 开始试听后通知全局标题音乐让出播放通道。
    inline bool MusicRoomTrackActive = false;

    inline bool BossMusicActive = false;
    inline bool DevStartAtBoss = false;
    inline bool DevPlayerInvincible = false;

    constexpr int MinimumVolume = 0;
    constexpr int MaximumVolume = 100;
    constexpr int VolumeStep = 5;
}
