/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     game_state_run.h
    Desc:     the game main state (when we actually play the game)

    Created:  12.12.2026 by DimaSkup
\**********************************************************************************/
#ifndef GAME_STATE_RUN_H
#define GAME_STATE_RUN_H

#include "game_state_base.h"
#include "vec2.h"

//-----------------------------------------------
// forward declaration (pointer use only)
//-----------------------------------------------
class UI_Game;
class DbgRender;

//-----------------------------------------------

class GameStateRun : public IGameState
{
public:
    GameStateRun();
    ~GameStateRun();

    virtual void Init()                 override;
    virtual void OnEnter()              override;
    virtual void ProcessInput()         override;
    virtual void Update(const float dt) override;
    virtual void OnExit()               override;
    virtual void Render()               override;

private:
    void TriggerVisibleTriggers();
    void ProcessInputConsole();
    //void CollectRenderItemsTextures();

    bool IsMouseHoverAnyEnemy(const Vec2i mousePosW) const;

private:
    DbgRender* pDbgRender_;
};

#endif