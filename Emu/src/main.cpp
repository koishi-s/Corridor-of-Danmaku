#include "core/Game.h"

int main()
{
    // Game 负责窗口、主循环以及各游戏状态的统一调度。
    Game game;
    game.run();

    return 0;
}
