/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename: ui_game.h
    Desc:     functional for in-game user interface
    Created:  18.08.2026 by DimaSkup
\**********************************************************************************/
#ifndef UI_GAME_H
#define UI_GAME_H

#include "types.h"
#include "cvector.h"

//---------------------------------------------------------
// class name:  UI_Game
//---------------------------------------------------------
class UI_Game
{
public:
   

public:
    void Init();

    void Update();

    void RenderSceneUI();
    void RenderMouseCursor();

private:

    void UpdatePlayerHpBar();

private:
    cvector<EntityID> uiItems_;
    TexID             texIdMouseCursor_;
};

#endif
