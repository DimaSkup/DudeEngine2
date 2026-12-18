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

#include "components/sprite.h"
#include "components/health.h"


//*****************************************************************************
// 
//                          INITIALIZATION
// 
//*****************************************************************************

//---------------------------------------------------------
// init this shit
//---------------------------------------------------------
void UI_Game::Init()
{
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

    texIdMouseCursor_ = g_AssetMgr.GetTexId("ui_mouse_cursor");
    assert(texIdMouseCursor_ != INVALID_TEX_ID);
}

//*****************************************************************************
// 
//                             UPDATE
// 
//*****************************************************************************

//---------------------------------------------------------
// update UI elements over the time
//---------------------------------------------------------
void UI_Game::Update()
{
    UpdatePlayerHpBar();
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


//*****************************************************************************
// 
//                              RENDER
// 
//*****************************************************************************

//---------------------------------------------------------
// render UI elements when we are in the game
//---------------------------------------------------------
void UI_Game::RenderSceneUI()
{
    for (index i = 0; i < uiItems_.size(); ++i)
    {
        Entity* pEntt = g_EnttMgr.GetEntt(uiItems_[i]);
        Sprite* pSpr = pEntt->GetComponent<Sprite>();
        assert(pSpr);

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
    Texture*        tex = g_AssetMgr.GetTex(texIdMouseCursor_);
    const Recti srcRect = { 0, tex->w, 0, tex->h };
    const Mouse&      m = GetMouseState();
    const Recti dstRect = { m.px, m.px + tex->w, m.py, m.py + tex->h };

    g_Render.DrawRect(tex, srcRect, dstRect, COLOR_WHITE, NO_FLIP, NO_ROTATION_CENTER, NO_ROTATION);
}