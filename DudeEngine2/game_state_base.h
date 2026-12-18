/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     game_state_base.h
    Desc:     basic class for game states;
              each game state has its own Init/Update/Render/etc. implementations
              so we can just switch between states and thus replace the whole pipeline;

              this whole system works somewhat like a State Machine

    Created:  12.12.2026 by DimaSkup
\**********************************************************************************/
#ifndef I_GAME_STATE_H
#define I_GAME_STATE_H


enum eGameState
{
    MODE_GAME = 0,
    MODE_EDITOR,
    MODE_SANDBOX,
    MODE_MENU,

    NUM_GAME_STATES
};

//-----------------------------------------------

class IGameState
{
public:
    virtual ~IGameState() {};

    virtual void Init() = 0;                    // called once when engine starts

    virtual void OnEnter() = 0;                 // called once when we switch to this state
    virtual void ProcessInput() = 0;            // called each frame to handle input from devices
    virtual void Update(const float dt) = 0;    // called each frame
    virtual void OnExit() = 0;                  // called once when we switch from this state

    virtual void Render() = 0;
};

#endif