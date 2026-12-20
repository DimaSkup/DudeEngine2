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
// different types of mouse cursor
//---------------------------------------------------------
enum eMouseCursorType
{
    MOUSE_TYPE_DEFAULT = 0,
    MOUSE_TYPE_MOVE_FINGER,
    MOUSE_TYPE_FEATHER,
    MOUSE_TYPE_EYE,
    MOUSE_TYPE_SWORD,

    NUM_MOUSE_CURSOR_TYPES
};

//---------------------------------------------------------
// class name:  UI_Game
//---------------------------------------------------------
class UI_Game
{
public:
    UI_Game();

    void Init();
    void Update();

    void RenderSceneUI();
    void RenderMouseCursor();

private:
    void UpdatePlayerHpBar();

private:
    cvector<EntityID> uiItems_;
    EntityID          mouseCursors_[NUM_MOUSE_CURSOR_TYPES];
};

//---------------------------------------------------------
// global instance (I don't give a fuck)
//---------------------------------------------------------
extern UI_Game g_UiGame;



#endif
