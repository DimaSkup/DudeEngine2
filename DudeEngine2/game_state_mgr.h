/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     game_state_mgr.h
    Desc:     a manager/storage for all the game states;

    Created:  12.12.2026 by DimaSkup
\**********************************************************************************/
#ifndef GAME_STATE_MGR_H
#define GAME_STATE_MGR_H

#include "game_state_base.h"

//-----------------------------------------------

class GameStateMgr
{
private:
    IGameState* states_[NUM_GAME_STATES];
    IGameState* pCurrState_;

public:
    GameStateMgr();
    ~GameStateMgr();

    void        RegState(const eGameState type, IGameState* pGameState);
    void        SwitchState(const eGameState type);

    eGameState  GetCurrStateType() const;
    IGameState* GetCurrState() const;
};

#endif
