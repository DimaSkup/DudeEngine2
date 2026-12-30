/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     game_state_menu.h
    Desc:     a state for the game menu

    Created:  12.12.2026 by DimaSkup
\**********************************************************************************/
#ifndef GAME_STATE_MENU_H
#define GAME_STATE_MENU_H

#include "game_state_base.h"

#include "rect.h"
#include "types.h"
#include "color.h"

//---------------------------------------------------------
// forward declaration (pointer use only)
//---------------------------------------------------------
struct Texture;
class Entity;
class DbgRender;

//---------------------------------------------------------

class GameStateMenu : public IGameState
{
public:
    enum eMenuMode
    {
        MENU_DEFAULT,       // we got here when just run the game
        MENU_SAVE_GAME,
        MENU_LOAD_GAME,
        MENU_GAME_PAUSED,   
    };

    enum eBtnState : uint8
    {
        BTN_STATE_DEFAULT,
        BTN_STATE_HOVERED,
        BTN_STATE_CLICK,      // single event: button has just been pressed
        BTN_STATE_DOWN,
        BTN_STATE_RELEASED,   // single event: button has just been released

        NUM_BTN_STATES,
    };

    enum eGameMenuBtnType
    {
        MENU_BTN_CONTINUE,
        MENU_BTN_SANDBOX,
        MENU_BTN_NEW_GAME,
        MENU_BTN_SAVE_GAME,
        MENU_BTN_LOAD_GAME,
        MENU_BTN_OPTIONS,
        MENU_BTN_QUIT,

        NUM_GAME_MENU_BUTTONS,
    };

    struct Button
    {
        uint32    state    : 3;         // look eBtnState
        uint32    textPosX : 14;        // text position on the screen
        uint32    textPosY : 14;

        char      key[16];            

        // which part of a texture is used to sample a button 
        uint16    srcX0;
        uint16    srcX1;
        uint16    srcY0;
        uint16    srcY1;

        // where and which size render a button               
        uint16    dstX0;
        uint16    dstX1;
        uint16    dstY0;
        uint16    dstY1;

        // button events
        EventID   onHover;
        EventID   onClick;
        EventID   onRelease;

        // events additional data
        EventData onHoverData;
        EventData onClickData;
        EventData onReleaseData;
    };

public:
    GameStateMenu();
    ~GameStateMenu();

    virtual void Init()                 override;
    virtual void OnEnter()              override;
    virtual void ProcessInput()         override;
    virtual void Update(const float dt) override;
    virtual void OnExit()               override;
    virtual void Render()               override;

private:
    void RegButton(
        const eGameMenuBtnType type,
        const char* key,
        const Recti& srcRect,
        const Recti& dstRect,
        const EventID onHover,
        const EventID onClick,
        const EventID onRelease);

    void  UpdateButton(Button& btn);
    TexID GetBtnCurrTexture(const Button& btn) const;
    bool  IsWithinButton(const Button& btn, const Vec2i p) const;

    void DrawButtons();

private:
    DbgRender*  pDbgRender_;
    Entity*     pBackpanelEntt_;                    // an animated (or not) panel behind the buttons

    Button      buttons_[NUM_GAME_MENU_BUTTONS];    // all the buttons for the menu

    Color       btnColor_;                          // color (tint) of each button   
    Color       btnTextColor_;                      // color of each text for each button
    Color       btnTextShadowColor_;                // color of text shadows

    uint16      btnsFadeInMs_;
    uint8       btnTextShadowOffsetX_;
    uint8       btnTextShadowOffsetY_;
    
    TexID       texIdUp_;                           // default texture for the button                     
    TexID       texIdHover_;                        // used when btn is hovered by mouse                                
    TexID       texIdDown_;                         // used when btn is pressed
    TexID       texIdMenuBg_;                       // background image
};

#endif