#include "StateStack.h"

#include "../states/GameOverState.h"
#include "../states/EndingState.h"
#include "../states/LoadingState.h"
#include "../states/ManualState.h"
#include "../states/MenuState.h"
#include "../states/MusicRoomState.h"
#include "../states/OptionState.h"
#include "../states/PauseState.h"
#include "../states/PlayDataState.h"
#include "../states/PlayState.h"
#include "../states/PracticeState.h"

StateStack::StateStack()
    : currentState(nullptr)
    , suspendedPlayState(nullptr)
    , exitRequested(false)
{
}

void StateStack::switchTo(StateID id)
{
    // Exit 是关闭程序的请求，不需要创建对应的可绘制状态。
    if (id == StateID::Exit)
    {
        exitRequested = true;
        return;
    }

    // 暂停或死亡时暂存当前游戏，以便在菜单下方显示冻结的最后一帧。
    if ((id == StateID::Pause || id == StateID::GameOver)
        && currentState && currentState->id() == StateID::Play)
    {
        suspendedPlayState = std::move(currentState);
        currentState = createState(id);
        return;
    }

    // Pause 请求返回 Play 时，恢复暂停前保存的游戏实例。
    if (id == StateID::Play && currentState && currentState->id() == StateID::Pause
        && suspendedPlayState)
    {
        currentState = std::move(suspendedPlayState);
        return;
    }

    // 回标题或重新开始时不再保留旧游戏。
    suspendedPlayState.reset();
    currentState = createState(id);
}

void StateStack::handleEvent(const sf::Event& event)
{
    if (!currentState)
    {
        return;
    }

    applyTransition(currentState->handleEvent(event));
}

void StateStack::update(float dt)
{
    if (!currentState)
    {
        return;
    }

    applyTransition(currentState->update(dt));
}

void StateStack::render(sf::RenderWindow& window)
{
    // 暂停和死亡菜单绘制前先显示被冻结的游戏画面。
    if (currentState
        && (currentState->id() == StateID::Pause || currentState->id() == StateID::GameOver)
        && suspendedPlayState)
    {
        suspendedPlayState->render(window);
    }

    if (currentState)
    {
        currentState->render(window);
    }
}

StateID StateStack::currentStateId() const
{
    return currentState ? currentState->id() : StateID::Menu;
}

bool StateStack::shouldExit() const
{
    return exitRequested;
}

std::unique_ptr<GameState> StateStack::createState(StateID id) const
{
    // 新增界面状态时，需要在这里补充对应的创建分支。
    switch (id)
    {
    case StateID::LoadingMenu:
        return std::make_unique<LoadingState>(StateID::LoadingMenu, StateID::Menu);
    case StateID::LoadingPlay:
        return std::make_unique<LoadingState>(StateID::LoadingPlay, StateID::Play);
    case StateID::LoadingPractice:
        return std::make_unique<LoadingState>(StateID::LoadingPractice, StateID::Practice);
    case StateID::Menu:
        return std::make_unique<MenuState>();
    case StateID::PlayData:
        return std::make_unique<PlayDataState>();
    case StateID::Manual:
        return std::make_unique<ManualState>();
    case StateID::MusicRoom:
        return std::make_unique<MusicRoomState>();
    case StateID::Option:
        return std::make_unique<OptionState>();
    case StateID::Play:
        return std::make_unique<PlayState>();
    case StateID::Practice:
        return std::make_unique<PracticeState>();
    case StateID::Pause:
        return std::make_unique<PauseState>();
    case StateID::GameOver:
        return std::make_unique<GameOverState>();
    case StateID::Ending:
        return std::make_unique<EndingState>();
    case StateID::Exit:
        break;
    }

    return std::make_unique<MenuState>();
}

void StateStack::applyTransition(std::optional<StateID> nextState)
{
    // 空值代表当前状态没有提出切换请求。
    if (nextState)
    {
        switchTo(*nextState);
    }
}
