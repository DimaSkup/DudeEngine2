/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     game_state_run.cpp
    Desc:     the game main state (when we actually play the game)

    Created:  12.12.2026 by DimaSkup
\**********************************************************************************/
#include "game_state_run.h"
#include "input.h"
#include "event_mgr.h"
#include "asset_mgr.h"
#include "entity_mgr.h"
#include "ui_text_mgr.h"        // for text drawing
#include "ui_game.h"
#include "lua_stuff.h"          // for LUA scripting
#include "log.h"
#include "r_main.h"             // rendering backend
#include "r_list.h"             // rendering lists
#include "frustum_cull.h"
#include "game_data.h"          
#include "game_stat.h"
#include "timer.h"
#include "console.h"
#include "fog.h"
#include "camera.h"
#include "ai_path_finding.h"

#include "components/player.h"
#include "components/transform.h"
#include "components/trigger.h"
#include "components/collider.h"
#include "components/enemy.h"


//---------------------------------------------------------
// private helpers forward declaration
//---------------------------------------------------------
void UpdatePlayer();
void UpdatePlayerFSM(Entity* pEntt);
void UpdateEnemies();
void UpdateEnemyFSM(Entity* pEntt);

//---------------------------------------------------------
// do some initialization stuff for this specific game state
//---------------------------------------------------------
void GameStateRun::Init() 
{
    const EntityID fogId = g_EnttMgr.GetEntt("fog")->GetId();
    assert(fogId != INVALID_ENTT_ID);
    g_Fog.Init(fogId);
}

//---------------------------------------------------------
// called once each time when we switch to this game state
//---------------------------------------------------------
void GameStateRun::OnEnter() 
{
    LogDbg(LOG, "switch to game mode");
    g_Render.SetFullscreen(true);
    g_Render.ShowSysCursor(false);
    g_EnttMgr.SetShowLayer(LAYER_UI, true);

    g_GameData.wndSize = g_Render.GetWndSize();
    SetCameraSize(g_GameData.wndSize);           // camera's size is the same as window
    g_GameData.viewportTopLeft = { 0,0 };
    g_GameData.bGamePaused = false;
}

//---------------------------------------------------------
// called each frame to handle input from devices
//---------------------------------------------------------
void GameStateRun::ProcessInput()
{
    // handle input into the console
    if (g_GameData.bUseConsole)
    {
        ProcessInputConsole();
        return;
    }

    // handle in-game input
    InputEvent e;

    while (InputGetEvent(&e))
    {
        if (e.type == EVENT_QUIT)
        {
            g_EventMgr.PostEvent("QUIT_GAME", NO_DELAY, NO_ADDITIONAL_DATA);
        }

        if (e.type == EVENT_KEYDOWN)
        {
            LuaCall("PlayerInput");

            const bool bRepeat = e.keyboard.bRepeat;

            if (e.keyboard.code == KEY_ESCAPE && !bRepeat)
            {
                EventData data;
                data.ix = MODE_MENU;
                g_EventMgr.PostEvent("SWITCH_GAME_STATE", NO_DELAY, &data);
            }

            else if (e.keyboard.code == KEY_F1 && !bRepeat)
            {
                EventData data;
                data.ix = MODE_EDITOR;
                g_EventMgr.PostEvent("SWITCH_GAME_STATE", NO_DELAY, &data);
            }

            else if (e.keyboard.code == KEY_F3 && !bRepeat)
            {
                g_GameData.bShowDebugInfo ^= g_GameData.bShowDebugInfo;
            }

            // hot-reload of Lua-scripts
            else if (e.keyboard.code == KEY_F4 && !bRepeat)
                LoadLuaScripts();

            // turn on using/rendering of the console
            else if (e.keyboard.code == KEY_NUMPAD0 && !bRepeat)
                g_GameData.bUseConsole = true;
        }

        else if (e.type == EVENT_MOUSE)
        {
            switch (e.mouse.type)
            {
                case MOUSE_MOVE:
                {
                    // update mouse position in world
                    const Vec2i camPos = GetCameraPos();
                    g_GameData.mousePosW.x = camPos.x + e.mouse.x;
                    g_GameData.mousePosW.y = camPos.y + e.mouse.y;
                    break;
                }
            }
        } // if mouse_event
    } // while
}

//---------------------------------------------------------
// called each frame
//---------------------------------------------------------
void GameStateRun::Update(const float dt) 
{
    //-----------------------
    // update fog
    //-----------------------
    if (g_GameData.bShowFog)
    {
        const TimePoint beg = Sys_TimePoint();
        g_Fog.Update();
        g_GameStat.updTimeMsComponents = Sys_Milliseconds(beg, Sys_TimePoint());
    }

    //-----------------------
    // update player and enemies
    //-----------------------
    UpdatePlayer();
    UpdateEnemies();

    //-----------------------
    // exec gameplay scripts
    //-----------------------
    const TimePoint beg = Sys_TimePoint();
    LuaCall("OnUpdate");
    g_GameStat.updTimeMsLuaOnUpdate = Sys_Milliseconds(beg, Sys_TimePoint());

    //-----------------------
    // push visible entts into render lists (create render items)
    // and collect textures for each render item
    //-----------------------
    R_PushVisibleEnttsToRender();
    CollectRenderItemsTextures();
}

//---------------------------------------------------------
// called once each time when we switch from this game state
//---------------------------------------------------------
void GameStateRun::OnExit() 
{
}

//---------------------------------------------------------
// render stuff specific for this game state
//---------------------------------------------------------
void GameStateRun::Render() 
{
    if (!g_EnttMgr.HasEntts())
        return;

    // render map tiles (ground/water by itself)
    g_Render.DrawRenderItems(g_RenderLists[LAYER_TILEMAP].items);

    // render decals over the ground
    g_Render.DrawRenderItems(g_RenderLists[LAYER_GND_DECAL].items);

    // render scene objects
    g_Render.DrawRenderItems(g_RenderLists[LAYER_ENTITY].items);


    if (g_GameData.bShowFog)
        g_Fog.Render();

    if (g_EnttMgr.IsShowLayer(LAYER_UI))
    {
        // push game's UI elements for rendering
        //pUiGame_->RenderSceneUI();
    }

    // render game UI elements
    //g_Render.DrawRenderItems(g_RenderLists[LAYER_UI].items);

    //
    // render debugging stuff
    //
#if 0
    dbgRender_.Render(g_VisibleEntts[LAYER_ENTITY].entts,
                      GetVisibleTriggers(),
                      GetVisibleEnemies());

    if (g_GameData.bDebugAINavigation)
        aiPathFinding_.RenderDebug();
#endif

    LuaCall("RenderSceneUI");
    g_Text.Render();

    g_UiGame.RenderMouseCursor();

    if (g_GameData.bUseConsole)
    {
        ConsoleRender();
    }
}


//*****************************************************************************
//
//                         PRIVATE HELPERS
// 
//*****************************************************************************


//---------------------------------------------------------
// check if two input colliders intersect each other
//---------------------------------------------------------
bool IsCollide(const Collider* c1, const Collider* c2)
{
    assert(c1 && c2);

    const eColliderType type1 = c1->GetType();
    const eColliderType type2 = c2->GetType();

    if (type1 == COLLIDER_BOX)
    {
        // box vs box
        if (type2 == COLLIDER_BOX)
            return CollisionRectiRecti(c1->GetBoxInWorld(), c2->GetBoxInWorld());

        // box vs circle
        else if (type2 == COLLIDER_CIRCLE)
            return CollisionBoxCircle(c1->GetBoxInWorld(), c2->GetCircleInWorld());
    }

    else if (type1 == COLLIDER_CIRCLE)
    {
        // circle vs circle
        if (type2 == COLLIDER_CIRCLE)
            return CollisionCircleCircle(c1->GetCircleInWorld(), c2->GetCircleInWorld());

        // circle vs box
        else if (type2 == COLLIDER_BOX)
            return CollisionBoxCircle(c2->GetBoxInWorld(), c1->GetCircleInWorld());
    }

    LogErr(LOG, "unknown type of colliders (collider1: %d, collider2: %d)", (int)type1, (int)type2);
    return false;
}

//---------------------------------------------------------
// trigger the visible and intersected triggers
//---------------------------------------------------------
void GameStateRun::TriggerVisibleTriggers()
{
    const Entity*      pPlayer = g_EnttMgr.GetPlayer();
    const EntityID    playerId = pPlayer->GetId();
    const Collider* pPlayerCol = pPlayer->GetComponent<Collider>();

    // iterate through all the visible triggers
    for (EntityID trigId : GetVisibleTriggers())
    {
        Entity*  pTrigEntt = g_EnttMgr.GetEntt(trigId);
        Trigger*     pTrig = pTrigEntt->GetComponent<Trigger>();
        Collider* pTrigCol = pTrigEntt->GetComponent<Collider>();

        assert(pTrig);
        assert(pTrigCol && "trigger must have its own collider");

        // test collision against the player
        const bool bCollide = IsCollide(pTrigCol, pPlayerCol);

        // set that this trigger is triggered by the entity
        EventData eventData;
        memset(&eventData, 0, sizeof(eventData));
        eventData.senderId   = playerId;
        eventData.receiverId = trigId;              // owner or this trigger

        // switch states of the trigger
        switch (pTrig->GetState())
        {
            case TRIGGER_INACTIVE:     
            {
                if (bCollide)
                {
                    g_EventMgr.PostEvent(pTrig->GetOnEnter(), NO_DELAY, &eventData);
                    pTrig->SetState(TRIGGER_ON_ENTER);
                }
                break;
            }

            case TRIGGER_ON_ENTER:     
            {
                if (bCollide)
                {
                    pTrig->SetState(TRIGGER_ON_COLLIDE);
                }
                else
                {
                    pTrig->SetState(TRIGGER_ON_LEAVE);
                }
                break;
            }

            case TRIGGER_ON_COLLIDE:  
            {
                if (bCollide)
                {
                    assert(pTrig->GetType() != TRIGGER_ONCE);

                    g_EventMgr.PostEvent(pTrig->GetOnCollide(), NO_DELAY, &eventData);
                }
                else
                {
                    pTrig->SetState(TRIGGER_ON_LEAVE);
                }
                break;
            }

            case TRIGGER_ON_LEAVE:     
            {
                g_EventMgr.PostEvent(pTrig->GetOnLeave(), NO_DELAY, &eventData);
                pTrig->SetState(TRIGGER_INACTIVE);
                break;
            }
        }
    }
}

//---------------------------------------------------------
// helper for processing input in the console
//---------------------------------------------------------
void GameStateRun::ProcessInputConsole()
{
    InputEvent e;

    while (InputGetEvent(&e))
    {
        if (e.type == EVENT_KEYDOWN)
        {
            // turn off using/rendering of the console
            if (e.keyboard.code == KEY_NUMPAD0 && !e.keyboard.bRepeat)
                g_GameData.bUseConsole = false;

            // execute a command
            else if (e.keyboard.code == KEY_ENTER && !e.keyboard.bRepeat)
                ConsoleProc();

            // print into console
            else if (!e.keyboard.bRepeat)
                ConsoleInput(e.keyboard.code);
        }
    }
}

//---------------------------------------------------------
// get a texture for each render item of each render list
//---------------------------------------------------------
void GameStateRun::CollectRenderItemsTextures()
{
    for (int i = 0; i < NUM_LAYERS; ++i)
    {
        cvector<RenderItem>& items = g_RenderLists[i].items;

        // for tilemaps we use the same texture for each item
        if (i == LAYER_TILEMAP && !items.empty())
        {
            Texture* pTex = g_AssetMgr.GetTex(items[0].texId);

            for (RenderItem& it : g_RenderLists[LAYER_TILEMAP].items)
                it.pTex = pTex;
        }

        // all the other layers...
        else
        {
            TexID texId = -1;
            Texture* pTex = nullptr;

            for (RenderItem& it : items)
            {
                // select another texture if need
                if (texId != it.texId)
                {
                    texId = it.texId;
                    pTex = g_AssetMgr.GetTex(texId);
                }

                it.pTex = pTex;
            }
        }
    }
}

//---------------------------------------------------------
// update all the player related stuff
//---------------------------------------------------------
void UpdatePlayer()
{
    const TimePoint beg = Sys_TimePoint();

    // update info about player's position
    Entity*       player = g_EnttMgr.GetPlayer();
    Transform*   playerT = player->GetComponent<Transform>();
    const Vec2 playerVel = player->GetComponent<Player>()->GetVelocity();

    g_GameData.playerPos = playerT->GetPos();
    g_GameData.playerCenter = playerT->GetCenter();

    UpdateCollision(player, playerVel, Sys_DeltaTime());

    UpdatePlayerFSM(player);
    g_GameStat.updTimeMsPlayer = Sys_Milliseconds(beg, Sys_TimePoint());
}

//---------------------------------------------------------
// Finite State Machine (FSM) for the player
//---------------------------------------------------------
void UpdatePlayerFSM(Entity* pEntt)
{
    assert(pEntt && pEntt->HasComponent(COMPONENT_PLAYER));

    switch (pEntt->GetState())
    {
        case ENTT_IDLE:     // default state (staying at one place and do nothing)
        {
            LuaCallVa("UpdatePlayerIdleState", "i", pEntt->GetId());
            break;
        }
        case ENTT_MOVE:      // movement: walk, run, etc.
        {
            LuaCallVa("UpdatePlayerMoveState", "i", pEntt->GetId());
            break;
        }
        case ENTT_ATTACK:   // attacking with weapon
        {
            LuaCallVa("UpdatePlayerAttackState", "i", pEntt->GetId());
            break;
        }
        case ENTT_DEATH:     // dies
            break;
        case ENTT_DAMAGE:    // takes damage
            break;
        case ENTT_BLOCK:     // block income attacks
            break;
        default:
            LogErr(LOG, "unknown state of player");
    }
}

//---------------------------------------------------------
// Finite State Machine (FSM) for enemies
//---------------------------------------------------------
void UpdateEnemyFSM(const EntityID enemyId, const eAIState state)
{
    assert(enemyId != INVALID_ENTT_ID);
    assert(state >= 0 && state < NUM_AI_STATES);

    switch (state)
    {
        case AI_IDLE:       // default state (staying at one place and do nothing)
        {
            LuaCallVa("UpdateEnemyIdleState", "i", enemyId);
            break;
        }
        case AI_MOVE:        // move around
        { 
            LuaCallVa("UpdateEnemyMoveState", "i", enemyId);
            break; 
        }
        case AI_ATTACK:     // attack the player
        {
            LuaCallVa("UpdateEnemyAttackState", "i", enemyId);
            break;
        }
        
        case AI_DEATH:      // well... die
        { 
            break;
        }
        case AI_DAMAGE: 
        {
            break;
        }
        case AI_BLOCK: 
        { 
            break;
        }

        case AI_CHASE:      // chase the player 
        {
            LuaCallVa("UpdateEnemyChasingState", "i", enemyId);
            break;
        }

        default:
        {
            LogErr(LOG, "unknown state for enemy");
        }
    }
}

//---------------------------------------------------------
// update all the currently visible enemies
//---------------------------------------------------------
void UpdateEnemies()
{
    // calc duration of the enemies update process
    const TimePoint beg = Sys_TimePoint();
    
    const Vec2 playerCenter = g_GameData.playerCenter;

    //-----------------------
    // calc pathfinding for each visible enemy
    //-----------------------
    for (const EntityID enemyId : GetVisibleEnemies())
    {
        Entity* pEnemy = g_EnttMgr.GetEntt(enemyId);
        const Enemy* e = pEnemy->GetComponent<Enemy>();

        UpdateEnemyFSM(enemyId, e->GetCurrState());
        UpdateCollision(pEnemy, e->GetVelocity(), Sys_DeltaTime());

        // is enemy seeing the player?
        if (!e->IsSeePoint(playerCenter))
            continue;

        // search a path from the enemy to the player
        const Vec2 posEnemy = pEnemy->GetComponent<Transform>()->GetCenter();

        const TimePoint begPathFind = Sys_TimePoint();

        g_AIPathFinding.SetStart(posEnemy.x, posEnemy.y);
        g_AIPathFinding.SetEnd(playerCenter.x, playerCenter.y);
        g_AIPathFinding.SolveAStar();

        if (g_GameData.bDebugAINavigation)
            g_AIPathFinding.PushPathToRender();

        g_GameStat.updTimeMsAIPathfinding += Sys_Milliseconds(begPathFind, Sys_TimePoint());
    }

    g_GameStat.updTimeMsEnemies = Sys_Milliseconds(beg, Sys_TimePoint());
}