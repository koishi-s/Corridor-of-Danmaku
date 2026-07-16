#pragma once

#include "GameState.h"

#include <SFML/Graphics.hpp>

#include <memory>

class StateStack
{
public:
    StateStack();

    void switchTo(StateID id);
    void handleEvent(const sf::Event& event);
    void update(float dt);
    void render(sf::RenderWindow& window);

    StateID currentStateId() const;
    bool shouldExit() const;

private:
    // 根据编号创建具体状态，并集中执行状态提出的切换请求。
    std::unique_ptr<GameState> createState(StateID id) const;
    void applyTransition(std::optional<StateID> nextState);

    std::unique_ptr<GameState> currentState;
    // 暂停期间保留正在进行的游戏，解除暂停时恢复同一个实例。
    std::unique_ptr<GameState> suspendedPlayState;
    bool exitRequested;
};
