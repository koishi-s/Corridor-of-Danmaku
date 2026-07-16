#include "GameState.h"

GameState::GameState(StateID id)
    : stateId(id)
{
}

StateID GameState::id() const
{
    return stateId;
}
