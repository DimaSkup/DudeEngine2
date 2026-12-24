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
    MOUSE_TYPE_PRESSED,
    MOUSE_TYPE_WRITING,
    MOUSE_TYPE_EYE,
    MOUSE_TYPE_SWORD,
    MOUSE_TYPE_SWORD_ACTIVE,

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
    void Update(const float dt);

    void SetMouseCursorType(const eMouseCursorType type);

    void PushSceneUiToRender();
    void RenderMouseCursor();

private:
    void RegMouseCursor(const eMouseCursorType type, const Animation& anim);

    void UpdatePlayerHpBar();
    void UpdateMouseCursor(const float dt);

private:
    cvector<EntityID> uiItems_;
    EntityID          mouseCursors_[NUM_MOUSE_CURSOR_TYPES];
    eMouseCursorType  currCursorType_;
};

//---------------------------------------------------------
// global instance (I don't give a fuck)
//---------------------------------------------------------
extern UI_Game g_UiGame;



#endif
