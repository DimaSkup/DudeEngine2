/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     game_state_sandbox.h
    Desc:     a state for the sandbox

    Created:  12.12.2026 by DimaSkup
\**********************************************************************************/
#ifndef GAME_STATE_SANDBOX_H
#define GAME_STATE_SANDBOX_H

#include "game_state_base.h"

class GameStateSandbox : public IGameState
{
public:
    virtual void Init()                 override;
    virtual void OnEnter()              override;
    virtual void ProcessInput()         override;
    virtual void Update(const float dt) override;
    virtual void OnExit()               override;
    virtual void Render()               override;
};

#endif