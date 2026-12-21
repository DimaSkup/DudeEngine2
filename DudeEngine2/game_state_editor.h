/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     game_state_editor.h
    Desc:     a state for the engine's editor

    Created:  12.12.2026 by DimaSkup
\**********************************************************************************/
#ifndef GAME_STATE_EDITOR_H
#define GAME_STATE_EDITOR_H

#include "types.h"
#include "vec2.h"
#include "game_state_base.h"


// forward declaration (pointer use only)
class UI_Editor;
class ImGuiLayer;
class DbgRender;

//-----------------------------------------------

class GameStateEditor : public IGameState
{
public:
    GameStateEditor();
    ~GameStateEditor();

    virtual void Init()                 override;
    virtual void OnEnter()              override;
    virtual void ProcessInput()         override;
    virtual void Update(const float dt) override;
    virtual void OnExit()               override;
    virtual void Render()               override;

private:
    bool     ShowClosingEngineMessageBox();
    void     ChangeSelectedEnttsPos(Vec2i newCenter);
    EntityID PickEntt(const Vec2i posW, const eLayerType layer);

    void HandleMouseInputMove();
    void HandleMousePressLMB();
    void HandleKeyboardInput(const int keyCode, const bool bRepeat);

    void DrawHighlightSelectedEntts();

private:
    UI_Editor* pUiEditor_;
    ImGuiLayer* pImGuiLayer_;
    DbgRender* pDbgRender_;

    // we can hide an entity when select it and press H;
    // to show back all the hidden entts we need to press Alt+H;
    EntityID hiddenEntts_[MAX_NUM_HIDDEN_ENTTS];

    bool bEntityCreated_;       // is set to true when we have just created a new entity on scene, but not released LMB
};

#endif