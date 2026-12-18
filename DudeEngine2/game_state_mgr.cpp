/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     game_state_mgr.cpp
    Desc:     a manager/storage for all the game states;

    Created:  16.12.2026 by DimaSkup
\**********************************************************************************/
#include "game_state_mgr.h"
#include "log.h"
#include "mem_helpers.h"
#include <assert.h>

//---------------------------------------------------------
// default constructor
//---------------------------------------------------------
GameStateMgr::GameStateMgr() : pCurrState_(nullptr)
{
    for (int i = 0; i < NUM_GAME_STATES; ++i)
        states_[i] = nullptr;
}

//---------------------------------------------------------
//---------------------------------------------------------
GameStateMgr::~GameStateMgr()
{
    for (int i = 0; i < NUM_GAME_STATES; ++i)
        SafeDelete(states_[i]);
}

//---------------------------------------------------------
// register a new game state
//---------------------------------------------------------
void GameStateMgr::RegState(const eGameState type, IGameState* pGameState)
{
    assert(type >= 0 && type < NUM_GAME_STATES);
    assert(pGameState);
    assert(states_[type] == nullptr);

    states_[type] = pGameState;
}

//---------------------------------------------------------
// switch to another game state
//---------------------------------------------------------
void GameStateMgr::SwitchState(const eGameState type)
{
    assert(type >= 0 && type < NUM_GAME_STATES);
    assert(states_[type] != nullptr);

    // call the exit method of the existing state
    if (pCurrState_ != nullptr)
        pCurrState_->OnExit();

    // change state to the new one
    pCurrState_ = states_[type];

    // call the entry method of the new state
    pCurrState_->OnEnter();
}

//---------------------------------------------------------
// return a type of the current game state
//---------------------------------------------------------
eGameState GameStateMgr::GetCurrStateType() const
{
    if (pCurrState_ == nullptr)
        return NUM_GAME_STATES;

    for (int i = 0; i < NUM_GAME_STATES; ++i)
    {
        if (pCurrState_ == states_[i])
            return (eGameState)i;
    }

    LogErr(LOG, "current state is invalid");
    return NUM_GAME_STATES;
}

//---------------------------------------------------------
// return a ptr to the current game state
//---------------------------------------------------------
IGameState* GameStateMgr::GetCurrState() const
{
    assert(pCurrState_ != nullptr);
    return pCurrState_;
}