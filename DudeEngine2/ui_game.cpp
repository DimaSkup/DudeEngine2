/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename: ui_game.cpp
    Desc:     functional for in-game user interface
    Created:  18.08.2026 by DimaSkup
\**********************************************************************************/
#include "ui_game.h"
#include "input.h"
#include "asset_mgr.h"
#include "entity_mgr.h"
#include "r_main.h"
#include "macros.h"

#include "collision.h"
#include "frustum_cull.h"

#include "components/transform.h"
#include "components/sprite.h"
#include "components/health.h"


//*****************************************************************************
// 
//                          INITIALIZATION
// 
//*****************************************************************************

//---------------------------------------------------------
// instantiate a global instance
//---------------------------------------------------------
UI_Game g_UiGame;

//---------------------------------------------------------
// default constructor
//---------------------------------------------------------
UI_Game::UI_Game() :
    currCursorType_(MOUSE_TYPE_DEFAULT)
{
    memset(mouseCursors_, 0, sizeof(mouseCursors_));
}

//---------------------------------------------------------
// init this shit
//---------------------------------------------------------
void UI_Game::Init()
{
    //-----------------------
    // cache in-game UI items
    //-----------------------
    const char* items[] = {
        "ui_bar_player_main",
        "ui_bar_player_statues",
        "ui_ico_item_book",
        "ui_ico_item_sword",
        "ui_ico_item_staff_fire",
        "ui_ico_item_map",
    };

    for (size_t i = 0; i < ARRAY_SIZE(items); ++i)
    {
        const Entity* pEntt = g_EnttMgr.GetEntt(items[i]);
        const EntityID   id = pEntt->GetId();

        assert(id != INVALID_ENTT_ID);
        uiItems_.push_back(id);
    }
    

    //-----------------------
    // init all types of mouse cursors
    //-----------------------
    const char* cursorTexNames[] = {
        "ui_mouse_cursor_default",
        "ui_mouse_cursor_writing",
        "ui_mouse_cursor_sword"
    };

    const TexID texIdDefault = g_AssetMgr.GetTexId(cursorTexNames[0]);
    const TexID texIdWriting = g_AssetMgr.GetTexId(cursorTexNames[1]);
    const TexID texIdSword   = g_AssetMgr.GetTexId(cursorTexNames[2]);

    Entity* pEntt = nullptr;
    Transform*  t = nullptr;
    Sprite*  pSpr = nullptr;

    //-------------------------------------------

    pEntt = g_EnttMgr.AddEntt("mouse_cursor_default", LAYER_UI);
    mouseCursors_[MOUSE_TYPE_DEFAULT] = pEntt->GetId();
    t    = &pEntt->AddComponent<Transform>(Vec2(0,0), Vec2i(34,46), NO_SCALE);
    pSpr = &pEntt->AddComponent<Sprite>(texIdDefault, FIXED_ON_SCREEN);

    pSpr->SetShow(false);           // we will render it manually
    pSpr->SetSrcRectPos(0, 0);
    pSpr->SetSrcRectSize(34, 46);

    //-------------------------------------------

    pEntt = g_EnttMgr.AddEntt("mouse_cursor_pressed", LAYER_UI);
    mouseCursors_[MOUSE_TYPE_PRESSED] = pEntt->GetId();
    t    = &pEntt->AddComponent<Transform>(Vec2(0, 0), Vec2i(35, 46), NO_SCALE);
    pSpr = &pEntt->AddComponent<Sprite>(texIdDefault, FIXED_ON_SCREEN);

    pSpr->SetShow(false);           // we will render it manually
    pSpr->SetSrcRectPos(34, 0);
    pSpr->SetSrcRectSize(35, 46);

    //-------------------------------------------

    pEntt = g_EnttMgr.AddEntt("mouse_cursor_writing", LAYER_UI);
    mouseCursors_[MOUSE_TYPE_WRITING] = pEntt->GetId();

    const int frameTimeMs = 100;
    const int numFrames = 3;

    const Animation anim = g_AssetMgr.InitAnim(texIdWriting, frameTimeMs, numFrames, LOOPED_ANIM);
    const Vec2i    texSz = g_AssetMgr.GetTexSize(texIdWriting);

    const Vec2i frameSz = { texSz.w / numFrames, texSz.h };

    t    = &pEntt->AddComponent<Transform>(Vec2(0, 0), frameSz, NO_SCALE);
    pSpr = &pEntt->AddComponent<Sprite>(anim, FIXED_ON_SCREEN);

    pSpr->SetShow(false);           // we will render it manually
    pSpr->SetSrcRectSize(frameSz);

    //-------------------------------------------

    pEntt = g_EnttMgr.AddEntt("mouse_cursor_sword", LAYER_UI);
    mouseCursors_[MOUSE_TYPE_SWORD] = pEntt->GetId();

            pEntt->AddComponent<Transform>(Vec2(0, 0), Vec2i(37, 37), NO_SCALE);
    pSpr = &pEntt->AddComponent<Sprite>(texIdSword, FIXED_ON_SCREEN);
    
    pSpr->SetShow(false);           // we will render it manually
    pSpr->SetSrcRectSize(37, 37);
}

//*****************************************************************************
// 
//                             UPDATE
// 
//*****************************************************************************

//---------------------------------------------------------
// Desc:  update UI elements over the time
// Args:  dt - delta time
//---------------------------------------------------------
void UI_Game::Update(const float dt)
{
    UpdatePlayerHpBar();
    UpdateMouseCursor(dt);
}

//---------------------------------------------------------
// update width of the player's hp bar to have length according to health
//---------------------------------------------------------
void UI_Game::UpdatePlayerHpBar()
{
#if 0
    Entity* player = g_EnttMgr.GetPlayer();
    Entity* pHpBar = g_EnttMgr.GetEntt("player_hp");
    Transform* t = pHpBar->GetComponent<Transform>();

    Vec2i sz = t->GetLocalSize();
    static float fullWidth = (float)sz.w;
    const float dx = fullWidth * 0.01f;
    const int hp = player->GetComponent<Health>()->GetHP();

    sz.w = (int)(dx * (float)hp);

    // HACK to prevent fucking crash: any stuff on screen must have at least 1 pixel
    if (sz.w <= 0)
        sz.w = 1;

    t->SetLocalSize(sz);
#endif
}

//---------------------------------------------------------
// update position and state of the mouse cursor (image)
//---------------------------------------------------------
void UI_Game::UpdateMouseCursor(const float dt)
{
    const Mouse& m = GetMouseState();
    const bool bMousePressed = m.button[MOUSE_L].bPressed || m.button[MOUSE_L].bDown;
    const bool bHoverEnemy = IsMouseHoverAnyEnemy(m.px, m.py);

    switch (currCursorType_)
    {
        case MOUSE_TYPE_DEFAULT:
        {
            if (bHoverEnemy)
                currCursorType_ = MOUSE_TYPE_SWORD;

            else if (bMousePressed)
                currCursorType_ = MOUSE_TYPE_PRESSED;
            break;
        }
        case MOUSE_TYPE_PRESSED:
        {
            if (!bMousePressed)
                currCursorType_ = MOUSE_TYPE_DEFAULT;
            break;
        }
        case MOUSE_TYPE_SWORD:
        {
            if (!bHoverEnemy)
                currCursorType_ = MOUSE_TYPE_DEFAULT;
            break;
        }
    }

    // update cursor's animation
    Entity* pCursor = g_EnttMgr.GetEntt(mouseCursors_[currCursorType_]);
    Transform* t = pCursor->GetComponent<Transform>();
    Sprite* pSpr = pCursor->GetComponent<Sprite>();
    assert(pSpr);

    t->SetPos((float)m.px, (float)m.py);
    pSpr->Update(dt);
}

//---------------------------------------------------------
// setup a current type of the mouse cursor
//---------------------------------------------------------
void UI_Game::SetMouseCursorType(const eMouseCursorType type)
{
    assert(type >= 0 && type < NUM_MOUSE_CURSOR_TYPES);
    currCursorType_ = type;
}


//*****************************************************************************
// 
//                              RENDER
// 
//*****************************************************************************

//---------------------------------------------------------
// render UI elements when we are in the game
//---------------------------------------------------------
void UI_Game::PushSceneUiToRender()
{
    for (index i = 0; i < uiItems_.size(); ++i)
    {
        Entity* pEntt = g_EnttMgr.GetEntt(uiItems_[i]);
        Sprite* pSpr = pEntt->GetComponent<Sprite>();
        assert(pSpr);
        assert(pSpr->GetTexId() != INVALID_TEX_ID);

        pSpr->SetShow(true);
        pSpr->Render();
        pSpr->SetShow(false);
    }
}

//---------------------------------------------------------
// draw a mouse cursor
//---------------------------------------------------------
void UI_Game::RenderMouseCursor()
{
    const Entity* pCursor = g_EnttMgr.GetEntt(mouseCursors_[currCursorType_]);
    const Sprite*    pSpr = pCursor->GetComponent<Sprite>();
    assert(pSpr);

    Texture* pTex = g_AssetMgr.GetTex(pSpr->GetTexId());
    Recti     dst = pSpr->GetDstRect();

    // hacky-fucky offset up
    if (currCursorType_ == MOUSE_TYPE_WRITING)
    {
        int offsetY = (int)((dst.x1 - dst.x0) * 0.7f);
        dst.y0 -= offsetY;
        dst.y1 -= offsetY;
    }

    g_Render.DrawRect(pTex, 
                      pSpr->GetSrcRect(),       // which part of texture to take
                      dst,                      // where to render on the screen
                      COLOR_WHITE,
                      NO_FLIP, 
                      NO_ROTATION_CENTER, 
                      NO_ROTATION);
}

//---------------------------------------------------------
// return true if mouse hovering any enemy
//---------------------------------------------------------
bool UI_Game::IsMouseHoverAnyEnemy(const int mousePX, const int mousePY)
{
    const Vec2i mousePos = { mousePX, mousePY };

    for (const EntityID id : GetVisibleEnemies())
    {
        const Transform* t = g_EnttMgr.GetEntt(id)->GetComponent<Transform>();

        if (CollisionRectPoint(t->GetRectiW(), mousePos))
            return true;
    }
    return false;
}