/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     game_state_menu.cpp
    Desc:     a state for the game menu

    Created:  12.12.2026 by DimaSkup
\**********************************************************************************/
#include "game_state_menu.h"
#include "event_mgr.h"
#include "collision.h"
#include "ui_text_mgr.h"
#include "asset_mgr.h"
#include "texture.h"
#include "input.h"
#include "game_data.h"
#include "r_main.h"
#include "log.h"
#include "file.h"
#include "vec4.h"
#include "timer.h"
#include "entity_mgr.h"
#include "components/sprite.h"
#include "math_helpers.h"
#include <assert.h>


// if we don't want any event for button's specific action (hover, click, release)
static const EventID NO_EVENT = INVALID_EVENT_ID;

//---------------------------------------------------------
// parameters for the menu elements initialization
//---------------------------------------------------------
struct MenuInitParams
{
    // ratio - percentage of the window size
    Vec2 btnPosRatio;
    Vec2 btnSizeRatio;
    Vec2 btnOffsetRatio;    // offset from prev btn

    Vec2 backpanelPosRatio;
    Vec2 backpanelSizeRatio;

    Vec4ui btnColor;         // tint for all the buttons (each channel in range [0,255])
    Vec4ui btnTextColor;
    Vec4ui btnTextShadowColor;
    Vec2i  btnTextShadowOffset;

    TexID texIdBtnUp;
    TexID texIdBtnHover;
    TexID texIdBtnDown;

    TexID texIdMouseCursor;
    TexID texIdMenuBg;
    TexID texIdMenuBackpanel;

    int   backpanelNumFrames;
    int   backpanelFadeInMs;
    int   btnsFadeInMs;
};

//---------------------------------------------------------

inline uint32 ToU32Color(const Vec4ui& c)
{
    return RGBATOU32(c.r, c.g, c.b, c.a);
}

//---------------------------------------------------------
// forward decl of private helpers
//---------------------------------------------------------
void ReadInitParams(const char* filepath, MenuInitParams* pOutParams);

//---------------------------------------------------------
// default constructor
//---------------------------------------------------------
GameStateMenu::GameStateMenu() :
    pBackpanelEntt_(nullptr),
    btnColor_(COLOR_RED),
    btnTextColor_(COLOR_YELLOW),
    btnTextShadowColor_(COLOR_BLACK),
    btnsFadeInMs_(-1),
    texIdUp_(INVALID_TEX_ID),
    texIdHover_(INVALID_TEX_ID),
    texIdDown_(INVALID_TEX_ID),
    texIdMenuBg_(INVALID_TEX_ID),
    texIdMouseCursor_(INVALID_TEX_ID),
    btnTextShadowOffsetX_(-1),
    btnTextShadowOffsetY_(-1)
{
    memset(buttons_, 0, sizeof(buttons_));
}

//---------------------------------------------------------
// do some initialization stuff for this specific game state
//---------------------------------------------------------
void GameStateMenu::Init()
{
    MenuInitParams initParams;
    ReadInitParams("init_menu.cfg", &initParams);

    // mul by 0.01f to prevent division by 100.0f each time when calc percentage of the screen
    const Vec2 wndSz = { g_GameData.wndSize.w*0.01f, g_GameData.wndSize.h*0.01f };

    // cache some data
    btnColor_.rgba           = ToU32Color(initParams.btnColor);
    btnTextColor_.rgba       = ToU32Color(initParams.btnTextColor);
    btnTextShadowColor_.rgba = ToU32Color(initParams.btnTextShadowColor);
    
    btnsFadeInMs_            = initParams.btnsFadeInMs;
    btnTextShadowOffsetX_    = initParams.btnTextShadowOffset.x;
    btnTextShadowOffsetY_    = initParams.btnTextShadowOffset.y;

    texIdUp_                 = initParams.texIdBtnUp;
    texIdHover_              = initParams.texIdBtnHover;
    texIdDown_               = initParams.texIdBtnDown;
    texIdMouseCursor_        = initParams.texIdMouseCursor;
    texIdMenuBg_             = initParams.texIdMenuBg;

    
    //--------------------------------------
    // create animated backpanel (the panel behind buttons)
    //--------------------------------------
    const int animFrameTimeMs = (int)(initParams.backpanelFadeInMs / (float)initParams.backpanelNumFrames);

    const AnimID animId = g_AssetMgr.AddAnim("game_menu_backpanel",
                                             initParams.texIdMenuBackpanel,
                                             animFrameTimeMs,
                                             initParams.backpanelNumFrames,
                                             !LOOPED_ANIM);
    
    const Animation& backpanelAnim = g_AssetMgr.GetAnim(animId);

    const Vec2 backpanelPos = Vec2Mul(wndSz, initParams.backpanelPosRatio);
    const Vec2 backpanelSz  = Vec2Mul(wndSz, initParams.backpanelSizeRatio);
    
    pBackpanelEntt_ = g_EnttMgr.AddEntt("game_menu_backpanel", LAYER_UI);
                  pBackpanelEntt_->AddComponent<Transform>(backpanelPos, backpanelSz, NO_SCALE);
    Sprite& spr = pBackpanelEntt_->AddComponent<Sprite>(backpanelAnim, FIXED_ON_SCREEN);

    // setup a size of a single frame
    const Vec2i texSz = g_AssetMgr.GetTexSize(initParams.texIdMenuBackpanel);
    spr.SetSrcRectSize({ texSz.w / initParams.backpanelNumFrames, texSz.h });

    //--------------------------------------
    // initialize all the buttons in the menu
    //--------------------------------------
    Texture* texBtnUp    = g_AssetMgr.GetTex(initParams.texIdBtnUp);
    Texture* texBtnHover = g_AssetMgr.GetTex(initParams.texIdBtnHover);
    Texture* texBtnDown  = g_AssetMgr.GetTex(initParams.texIdBtnDown);
    Texture* tex         = texBtnUp;

    // all kinds of buttons textures MUST have the same size
    assert((texBtnUp->w == texBtnHover->w) && (texBtnUp->h == texBtnHover->h));
    assert((texBtnUp->w == texBtnDown->w)  && (texBtnUp->h == texBtnDown->h));

    // calc buttons params: position, size, offset
    const int btnPosX    = (int)(initParams.btnPosRatio.x * wndSz.w);
    const int btnPosY    = (int)(initParams.btnPosRatio.y * wndSz.h);
    
    const int btnSizeX   = (int)(initParams.btnSizeRatio.x * wndSz.w);
    const int btnSizeY   = (int)(initParams.btnSizeRatio.y * wndSz.h);

    const int btnOffsetX = (int)(initParams.btnOffsetRatio.x * wndSz.w);
    const int btnOffsetY = (int)(initParams.btnOffsetRatio.y * wndSz.h);

    const Recti srcRect = { 0, tex->w, 0, tex->h };         // portion of the button's texture to use
    Recti       dstRect = { btnPosX, btnPosX + btnSizeX,
                            btnPosY, btnPosY + btnSizeY };
    
    Button* btn = nullptr;

    //-----------------------------
    // button: continue
    //-----------------------------
    RegButton(MENU_BTN_CONTINUE, "$continue", 
              srcRect, dstRect, 
              g_EventMgr.GetEventIdByName("MENU_BTN_HOVERED"),          // onHover
              NO_EVENT,                                                 // onClick
              g_EventMgr.GetEventIdByName("SWITCH_GAME_STATE"));        // onRelease

    btn = &buttons_[MENU_BTN_CONTINUE];
    btn->onReleaseData.ix = MODE_GAME;

#if 0
    //-----------------------------
    // button: sandbox
    //-----------------------------
    dstRect.x0 += btnOffsetX;
    dstRect.x1 += btnOffsetX;
    dstRect.y0 += btnOffsetY;
    dstRect.y1 += btnOffsetY;

    RegButton(MENU_BTN_SANDBOX, "sandbox",
              srcRect, dstRect,
              g_EventMgr.GetEventIdByName("MENU_BTN_HOVERED"),           // onHover
              NO_EVENT,                                                  // onClick
              g_EventMgr.GetEventIdByName("SWITCH_GAME_STATE")); // onRelease

    btn = &buttons_[MENU_BTN_SANDBOX];
    btn->onReleaseData.ix = MODE_SANDBOX;
#endif

    //-----------------------------
    // button: new game
    //-----------------------------
    dstRect.x0 += btnOffsetX;
    dstRect.x1 += btnOffsetX;
    dstRect.y0 += btnOffsetY;
    dstRect.y1 += btnOffsetY;

    RegButton(MENU_BTN_NEW_GAME, "$new_game",
              srcRect, dstRect,
              g_EventMgr.GetEventIdByName("MENU_BTN_HOVERED"),          // onHover
              NO_EVENT,                                                 // onClick
              g_EventMgr.GetEventIdByName("GOTO_CREATE_NEW_GAME"));     // onRelease

#if 0
    //-----------------------------
    // button: save game
    //-----------------------------
    dstRect.x0 += btnOffsetX;
    dstRect.x1 += btnOffsetX;
    dstRect.y0 += btnOffsetY;
    dstRect.y1 += btnOffsetY;

    RegButton(MENU_BTN_SAVE_GAME, "$save_game",
              srcRect, dstRect,
              g_EventMgr.GetEventIdByName("MENU_BTN_HOVERED"),  // onHover
              NO_EVENT,                                         // onClick
              g_EventMgr.GetEventIdByName("GOTO_SAVE_GAME"));   // onRelease
#endif

    //-----------------------------
    // button: load game
    //-----------------------------
    dstRect.x0 += btnOffsetX;
    dstRect.x1 += btnOffsetX;
    dstRect.y0 += btnOffsetY;
    dstRect.y1 += btnOffsetY;

    RegButton(MENU_BTN_LOAD_GAME, "$load_game",
              srcRect, dstRect,
              g_EventMgr.GetEventIdByName("MENU_BTN_HOVERED"),  // onHover
              NO_EVENT,                                         // onClick
              g_EventMgr.GetEventIdByName("GOTO_LOAD_GAME"));   // onRelease

    //-----------------------------
    // button: options
    //-----------------------------
    dstRect.x0 += btnOffsetX;
    dstRect.x1 += btnOffsetX;
    dstRect.y0 += btnOffsetY;
    dstRect.y1 += btnOffsetY;

    RegButton(MENU_BTN_OPTIONS, "$options",
              srcRect, dstRect,
              g_EventMgr.GetEventIdByName("MENU_BTN_HOVERED"),  // onHover
              NO_EVENT,                                         // onClick
              g_EventMgr.GetEventIdByName("GOTO_OPTIONS"));     // onRelease
    
    //-----------------------------
    // button: quit
    //-----------------------------
    dstRect.x0 += btnOffsetX;
    dstRect.x1 += btnOffsetX;
    dstRect.y0 += btnOffsetY;
    dstRect.y1 += btnOffsetY;

    RegButton(MENU_BTN_QUIT, "$quit",
              srcRect, dstRect,
              g_EventMgr.GetEventIdByName("MENU_BTN_HOVERED"),  // onHover
              NO_EVENT,                                         // onClick
              g_EventMgr.GetEventIdByName("QUIT_GAME"));        // onRelease
}

//---------------------------------------------------------
// called once each time when we switch to this game state
//---------------------------------------------------------
void GameStateMenu::OnEnter()
{
    g_GameData.bGamePaused = true;
    g_Render.SetFullscreen(true);
    g_Render.ShowSysCursor(false);
    g_GameData.wndSize = g_Render.GetWndSize();
    g_GameData.viewportTopLeft = { 0,0 };
    g_Text.ClearFadedTexts();

    g_AssetMgr.PlaySound("menu_background");
}

//---------------------------------------------------------
// called each frame to handle input from devices
//---------------------------------------------------------
void GameStateMenu::ProcessInput()
{
    InputEvent e;

    while (InputGetEvent(&e))
    {
        // switch to the GameStateRun (continue game)
        if (e.type == EVENT_KEYDOWN)
        {
            if (e.keyboard.code == KEY_ESCAPE && !e.keyboard.bRepeat)
            {
                EventData data;
                data.ix = MODE_GAME;
                g_EventMgr.PostEvent("SWITCH_GAME_STATE", NO_DELAY, &data);
            }
        }
    }
}

//---------------------------------------------------------
// called each frame to update this state
//---------------------------------------------------------
void GameStateMenu::Update(const float dt)
{
    for (int i = 0; i < NUM_GAME_MENU_BUTTONS; ++i)
    {
        UpdateButton(buttons_[i]);
    }

    // update animation
    Sprite* pSpr = pBackpanelEntt_->GetComponent<Sprite>();
    pSpr->Update(dt);
}

//---------------------------------------------------------
// called once each time when we switch from this game state
//---------------------------------------------------------
void GameStateMenu::OnExit()
{
}

//---------------------------------------------------------
// render stuff specific for this game state
//---------------------------------------------------------
void GameStateMenu::Render()
{
    //-----------------------
    // draw background
    //-----------------------
    Texture* pTex = g_AssetMgr.GetTex(texIdMenuBg_);
    Recti srcRect = { 0, pTex->w, 0, pTex->h };
    Recti dstRect = g_Render.GetWndRecti();

    g_Render.DrawRect(pTex, 
                      srcRect, 
                      dstRect, 
                      COLOR_WHITE, 
                      NO_FLIP, 
                      NO_ROTATION_CENTER, 
                      NO_ROTATION);

    //-----------------------
    // draw a backpanel (behind buttons)
    //-----------------------
    const Sprite* pSpr = pBackpanelEntt_->GetComponent<Sprite>();
    pTex = g_AssetMgr.GetTex(pSpr->GetTexId());

    g_Render.DrawRect(pTex,
        pSpr->GetSrcRect(),
        pSpr->GetDstRect(),
        COLOR_WHITE,
        NO_FLIP,
        NO_ROTATION_CENTER,
        NO_ROTATION);

    //-----------------------
    // draw buttons
    //-----------------------

    // can render buttons only after backpanel completely appears
    if (pSpr->IsAnimPlayedOnce())
        DrawButtons();

    //-----------------------
    // render in-game mouse cursor
    //-----------------------
    const Mouse& m = GetMouseState();
    pTex    = g_AssetMgr.GetTex(texIdMouseCursor_);
    srcRect = { 0, pTex->w, 0, pTex->h };
    dstRect = { m.px, m.px + pTex->w, m.py, m.py + pTex->h };

    g_Render.DrawRect(pTex, 
                      srcRect, 
                      dstRect, 
                      COLOR_WHITE,
                      NO_FLIP, 
                      NO_ROTATION_CENTER, 
                      NO_ROTATION);
}

//---------------------------------------------------------
// Desc:  register a button for the game menu
// Args:  onHover, onClick, onRelease - pass 'NO_EVENT' if you don't want 
//                                      any reaction to specific action with btn
//---------------------------------------------------------
void GameStateMenu::RegButton(
    const eGameMenuBtnType type,
    const char* key,
    const Recti& srcRect,
    const Recti& dstRect,
    const EventID onHover,
    const EventID onClick,
    const EventID onRelease)
{
    assert(type >= 0 && type < NUM_GAME_MENU_BUTTONS);
    assert(key && key[0] != '\0');

    Button* btn = &buttons_[type];
    memset(btn, 0, sizeof(Button));

    // store a semantic key to localized string
    snprintf(btn->key, sizeof(btn->key), "%s", key);

    //
    // center the text in a button
    //
    const Vec2i btnSz      = { dstRect.x1-dstRect.x0, dstRect.y1-dstRect.y0 };
    const Vec2i textSz     = g_Text.GetTextSize(FONT_TYPE_GAME, key);
    const Vec2i textOffset = { (btnSz.x-textSz.x)>>1, (btnSz.y-textSz.y)>>1 };

    //
    // setup the button
    //
    btn->srcX0     = srcRect.x0;
    btn->srcX1     = srcRect.x1;
    btn->srcY0     = srcRect.y0;
    btn->srcY1     = srcRect.y1;
                   
    btn->dstX0     = dstRect.x0;
    btn->dstX1     = dstRect.x1;
    btn->dstY0     = dstRect.y0;
    btn->dstY1     = dstRect.y1;

    btn->state     = BTN_STATE_DEFAULT;
    btn->textPosX  = dstRect.x0 + textOffset.x;
    btn->textPosY  = dstRect.y0 + textOffset.y - 3;
                   
    btn->onHover   = onHover;
    btn->onClick   = onClick;
    btn->onRelease = onRelease;
}

//---------------------------------------------------------
// update state of input button
//---------------------------------------------------------
void GameStateMenu::UpdateButton(Button& btn)
{
    const Mouse& m = GetMouseState();
    const Vec2i mousePos = { m.px, m.py };
    const Vec2i textOffsetWhenPressBtn = { 0, 0 };

    switch (btn.state)
    {
        case BTN_STATE_DEFAULT:
        {
            if (IsWithinButton(btn, mousePos))
            {
                btn.state = BTN_STATE_HOVERED;

                if (btn.onHover)
                    g_EventMgr.PostEvent(btn.onHover, NO_DELAY, &btn.onHoverData);
            }
            break;
        }

        case BTN_STATE_HOVERED:
        {
            if (!IsWithinButton(btn, mousePos))
            {
                btn.state = BTN_STATE_DEFAULT;
            }

            else if (m.button[MOUSE_L].bPressed || m.button[MOUSE_L].bDown)
                btn.state = BTN_STATE_CLICK;
           
            break;
        }

        case BTN_STATE_CLICK:
        {
            btn.textPosX += textOffsetWhenPressBtn.x;
            btn.textPosY += textOffsetWhenPressBtn.y;
            btn.state = BTN_STATE_DOWN;

            if (btn.onClick)
                g_EventMgr.PostEvent(btn.onClick, NO_DELAY, &btn.onClickData);

            break;
        }

        case BTN_STATE_DOWN:
        {
            if (m.button[MOUSE_L].bReleased)
                btn.state = BTN_STATE_RELEASED;
            break;
        }

        case BTN_STATE_RELEASED:
        {
            btn.textPosX -= textOffsetWhenPressBtn.x;
            btn.textPosY -= textOffsetWhenPressBtn.y;
            btn.state = BTN_STATE_HOVERED;

            if (btn.onRelease)
                g_EventMgr.PostEvent(btn.onRelease, NO_DELAY, &btn.onReleaseData);


#if 0
            if (btn.onRelease)
            {
                if (strcmp(btn.key, "$quit") == 0)
                {
                    const float delaySec = 0.0f;
                    g_EventMgr.PostEvent("MENU_BTN_RELEASED", NO_DELAY, NO_ADDITIONAL_DATA);
                    g_EventMgr.PostEvent(btn.onRelease, delaySec, NO_ADDITIONAL_DATA);
                }
            }
#endif
                
            break;
        }
    }
}

//---------------------------------------------------------
// return a current texture for input button according to its state
//---------------------------------------------------------
TexID GameStateMenu::GetBtnCurrTexture(const Button& btn) const
{
    switch (btn.state)
    {
        case BTN_STATE_DEFAULT:     return texIdUp_;
        case BTN_STATE_HOVERED:     return texIdHover_;
        case BTN_STATE_CLICK:       return texIdDown_;
        case BTN_STATE_DOWN:        return texIdDown_;
        case BTN_STATE_RELEASED:    return texIdUp_;
        default:                    return INVALID_TEX_ID;
    }
}

//---------------------------------------------------------
// is input point within the button? (box vs point test)
//---------------------------------------------------------
bool GameStateMenu::IsWithinButton(const Button& btn, const Vec2i p) const
{
    return ((btn.dstX0 <= p.x) && (p.x <= btn.dstX1) &&
            (btn.dstY0 <= p.y) && (p.y <= btn.dstY1));
}

//---------------------------------------------------------
// read params from a file for the menus (main, load_game, save_game, options, etc.)
//---------------------------------------------------------
void ReadInitParams(const char* filepath, MenuInitParams* pParams)
{
    assert(filepath && filepath[0] != '\0');
    assert(pParams);

    char value[64];
    int count = 0;

    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, "%s%s", ERR_OPEN_FILE, filepath);

    memset(pParams, 0, sizeof(*pParams));

    FileReadFloat2(fp, "btn_pos_ratio",          &pParams->btnPosRatio.x);
    FileReadFloat2(fp, "btn_size_ratio",         &pParams->btnSizeRatio.x);
    FileReadFloat2(fp, "btn_offset_ratio",       &pParams->btnOffsetRatio.x);

    FileReadUint4 (fp, "btn_color",              &pParams->btnColor.r);
    FileReadUint4 (fp, "btn_text_color",         &pParams->btnTextColor.r);
    FileReadUint4 (fp, "btn_text_shadow_color",  &pParams->btnTextShadowColor.r);
    FileReadInt2  (fp, "btn_text_shadow_offset", &pParams->btnTextShadowOffset.x);


    FileReadStr(fp, "tex_btn_up", value);
    pParams->texIdBtnUp = g_AssetMgr.GetTexId(value);
    assert(pParams->texIdBtnUp != INVALID_TEX_ID);

    FileReadStr(fp, "tex_btn_down", value);
    pParams->texIdBtnDown = g_AssetMgr.GetTexId(value);
    assert(pParams->texIdBtnDown != INVALID_TEX_ID);

    FileReadStr(fp, "tex_btn_hover", value);
    pParams->texIdBtnHover = g_AssetMgr.GetTexId(value);
    assert(pParams->texIdBtnHover != INVALID_TEX_ID);

    FileReadStr(fp, "tex_backpanel", value);
    pParams->texIdMenuBackpanel = g_AssetMgr.GetTexId(value);
    assert(pParams->texIdMenuBackpanel != INVALID_TEX_ID);

    FileReadStr(fp, "tex_mouse_cursor", value);
    pParams->texIdMouseCursor = g_AssetMgr.GetTexId(value);
    assert(pParams->texIdMouseCursor != INVALID_TEX_ID);
    
    FileReadStr(fp, "tex_bg", value);
    pParams->texIdMenuBg = g_AssetMgr.GetTexId(value);
    assert(pParams->texIdMenuBg != INVALID_TEX_ID);

    FileReadFloat2(fp, "backpanel_pos_ratio",  &pParams->backpanelPosRatio.x);
    FileReadFloat2(fp, "backpanel_size_ratio", &pParams->backpanelSizeRatio.x);

    FileReadInt   (fp, "backpanel_num_frames", &pParams->backpanelNumFrames);
    FileReadInt   (fp, "backpanel_fade_in_ms", &pParams->backpanelFadeInMs);
    FileReadInt   (fp, "btns_fade_in_ms",      &pParams->btnsFadeInMs);

    assert(pParams->backpanelNumFrames > 0);
    assert(pParams->backpanelFadeInMs >= 1);
    assert(pParams->btnsFadeInMs >= 1);

    fclose(fp);
}

//---------------------------------------------------------
// draw buttons in the game main menu
//---------------------------------------------------------
void GameStateMenu::DrawButtons()
{
    static float t = 0;
    t += Sys_DeltaTime();

    // setup alpha channel so buttons fade in
    const float alphaDx = 255.0f * 1000.0f / btnsFadeInMs_;
    const uint alpha = Clamp((uint)(alphaDx * t), 0U, 255U);

    Color btnColor = btnColor_;
    btnColor.a = alpha;
    
    Color textColor = btnTextColor_;
    textColor.a = alpha;

    g_Text.SetFontType(FONT_TYPE_GAME);
    g_Text.SetTextColor(textColor);
    g_Text.SetShadowColor(btnTextShadowColor_);
    g_Text.SetShadowOffset(btnTextShadowOffsetX_, btnTextShadowOffsetY_);
    g_Text.PushFlags(TEXT_SHADOWED);

    Texture* pTex = nullptr;
    TexID currTexId = 0;

    for (int i = 0; i < NUM_GAME_MENU_BUTTONS; ++i)
    {
        const Button& btn = buttons_[i];

        // not registered button
        if (btn.key[0] == '\0')
            continue;

        const TexID texId = GetBtnCurrTexture(btn);
        const Recti src = { btn.srcX0, btn.srcX1, btn.srcY0, btn.srcY1 };
        const Recti dst = { btn.dstX0, btn.dstX1, btn.dstY0, btn.dstY1 };

        // get a texture if need (prevent searching of a texture for each btn)
        if (currTexId != texId)
        {
            pTex = g_AssetMgr.GetTex(texId);
            currTexId = texId;
        }

        g_Render.DrawRect(pTex, src, dst, btnColor, NO_FLIP, NO_ROTATION_CENTER, NO_ROTATION);
        
        g_Text.SetPos(btn.textPosX, btn.textPosY);
        g_Text.Draw(btn.key);       // push text for rendering
    }

    // actually draw a text onto the screen
    g_Text.Render();
    g_Text.FlushFlags();
}