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
    RegMouseCursor(MOUSE_TYPE_DEFAULT,      g_AssetMgr.GetAnim("mouse_default"));
    RegMouseCursor(MOUSE_TYPE_PRESSED,      g_AssetMgr.GetAnim("mouse_press"));
    RegMouseCursor(MOUSE_TYPE_WRITING,      g_AssetMgr.GetAnim("mouse_writing"));
    RegMouseCursor(MOUSE_TYPE_SWORD,        g_AssetMgr.GetAnim("mouse_sword"));
    RegMouseCursor(MOUSE_TYPE_SWORD_ACTIVE, g_AssetMgr.GetAnim("mouse_swordRed"));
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
    
    switch (currCursorType_)
    {
        case MOUSE_TYPE_DEFAULT:
        {
            if (bMousePressed)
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
            if (bMousePressed)
                currCursorType_ = MOUSE_TYPE_SWORD_ACTIVE;
            break;
        }
        case MOUSE_TYPE_SWORD_ACTIVE:
        {
            if (!bMousePressed)
                currCursorType_ = MOUSE_TYPE_SWORD;
            break;
        }
    }

    // update cursor's position
    Entity* pCursor = g_EnttMgr.GetEntt(mouseCursors_[currCursorType_]);
    Transform* t = pCursor->GetComponent<Transform>();
    t->SetPos((float)m.px, (float)m.py);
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

    g_Render.DrawRectTex(pTex, 
                         pSpr->GetSrcRect(),       // which part of texture to take
                         dst,                      // where to render on the screen
                         COLOR_WHITE,
                         NO_FLIP, 
                         NO_ROTATION_CENTER, 
                         NO_ROTATION);
}

//---------------------------------------------------------
// Desc:  create and setup a new type of mouse cursor
// Args:  type   - which type of cursor we want to init
//        animId - id of animation (data) for this cursor 
// 
// NOTE:  you have to create an animation anyway, whenever animated cursor or not (only 1 frame)
//---------------------------------------------------------
void UI_Game::RegMouseCursor(const eMouseCursorType type, const Animation& anim)
{
    assert(type >= 0 && type < NUM_MOUSE_CURSOR_TYPES);
    assert(mouseCursors_[type] == INVALID_ENTT_ID);          // assert that this type is not registered yet

    const char* enttName = g_AssetMgr.GetAnimName(anim.id);  // use animation name for the entity as well
    Entity* pCursor = g_EnttMgr.AddEntt(enttName, LAYER_UI);
    mouseCursors_[type] = pCursor->GetId();

    const Vec2i   texSz = g_AssetMgr.GetTexSize(anim.texId);
    const Vec2i frameSz = { texSz.w / anim.numFrames, texSz.h };

                  pCursor->AddComponent<Transform>(Vec2(0, 0), frameSz, NO_SCALE);
    Sprite& spr = pCursor->AddComponent<Sprite>(anim, FIXED_ON_SCREEN);

    spr.SetShow(false);           // we will render it manually
    spr.SetSrcRectSize(frameSz);
}
