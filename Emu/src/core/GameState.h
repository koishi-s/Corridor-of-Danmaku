#pragma once

#include <SFML/Graphics.hpp>

#include <optional>

enum class StateID
{
    LoadingMenu,
    LoadingPlay,
    LoadingPractice,
    Menu,
    PlayData,
    Manual,
    MusicRoom,
    Option,
    Play,
    Practice,
    Pause,
    GameOver,
    Ending,
    Exit
};

// 所有界面状态的统一接口。返回 StateID 表示请求切换状态，返回空值则保持当前状态。
class GameState
{
public:
    explicit GameState(StateID id);
    virtual ~GameState() = default;

    StateID id() const;

    virtual std::optional<StateID> handleEvent(const sf::Event& event) = 0;
    virtual std::optional<StateID> update(float dt) = 0;
    virtual void render(sf::RenderWindow& window) = 0;

private:
    StateID stateId;
};
