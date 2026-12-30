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
#include "game_state_editor.h"
#include "input.h"
#include "r_main.h"
#include "r_list.h"
#include "log.h"
#include "entity_mgr.h"
#include "game_data.h"
#include "ui_editor.h"
#include "ui_text_mgr.h"        // for text rendering
#include "event_mgr.h"
#include "imgui_layer.h"
#include "macros.h"
#include "fog.h"
#include "camera.h"
#include "collision.h"
#include "mem_helpers.h"
#include "ui_game.h"
#include "r_debug.h"
#include "ai_path_finding.h"
#include "frustum_cull.h"

#include "components/collider.h"
#include "components/transform.h"
#include "components/sprite.h"

#include <tinyfiledialogs/tinyfiledialogs.h>  // for using OS filesystem dialog window


//---------------------------------------------------------
// default constructor
//---------------------------------------------------------
GameStateEditor::GameStateEditor() : bEntityCreated_(false)
{
    pUiEditor_   = NEW UI_Editor();
    pImGuiLayer_ = NEW ImGuiLayer();
    pDbgRender_  = NEW DbgRender();

    memset(hiddenEntts_, 0, sizeof(hiddenEntts_));
}

//---------------------------------------------------------
// descturctor
//---------------------------------------------------------
GameStateEditor::~GameStateEditor()
{
    SafeDelete(pUiEditor_);
    SafeDelete(pImGuiLayer_);
    SafeDelete(pDbgRender_);
}

//---------------------------------------------------------
// do some initialization stuff for this specific game state
//---------------------------------------------------------
void GameStateEditor::Init()
{
    assert(pImGuiLayer_);
    assert(pUiEditor_);

    if (!pImGuiLayer_->Init())
        LogFatal(LOG, "can't init ImGui");

    memset(hiddenEntts_, 0, sizeof(hiddenEntts_));

    pUiEditor_->SetSelectedEntt(0);
}

//---------------------------------------------------------
// called once each time when we switch to this game state
//---------------------------------------------------------
void GameStateEditor::OnEnter()
{
    LogDbg(LOG, "switch to editor mode");
    g_Render.SetFullscreen(false);
    g_Render.ShowSysCursor(true);
    g_EnttMgr.SetShowLayer(LAYER_UI, true);

    g_GameData.wndSize = g_Render.GetWndSize();
    SetCameraSize(g_GameData.wndSize);          // camera's size is the same as window
    g_GameData.bGamePaused = true;
}

//---------------------------------------------------------
// called each frame to handle input from devices
//---------------------------------------------------------
void GameStateEditor::ProcessInput()
{
    InputEvent e;

    while (InputGetEvent(&e))
    {
        if (e.type == EVENT_QUIT)
        {
            g_GameData.bRunning = ShowClosingEngineMessageBox();
        }

        else if (e.type == EVENT_MOUSE)
        {
            const Mouse& mouse = GetMouseState();

            if (e.mouse.type == MOUSE_MOVE)
                HandleMouseInputMove();
            
            else if (e.mouse.type == MOUSE_LPRESS)
                HandleMousePressLMB();

            else if (e.mouse.type == MOUSE_LRELEASE)
                bEntityCreated_ = false;
        }

        else if (e.type == EVENT_KEYDOWN)
        {
            HandleKeyboardInput(e.keyboard.code, e.keyboard.bRepeat);
        }
    }
}

//---------------------------------------------------------
// called each frame to update this game state
//---------------------------------------------------------
void GameStateEditor::Update(const float dt)
{
    R_PushSceneToRender();
}

//---------------------------------------------------------
// called once each time when we switch from this game state
//---------------------------------------------------------
void GameStateEditor::OnExit()
{
}

//---------------------------------------------------------
// render stuff specific for this game state
//---------------------------------------------------------
void GameStateEditor::Render()
{
    if (!g_EnttMgr.HasEntts())
        return;

    // in editor we render scene into a specific render target
    g_Render.BindRenderTarget(g_Render.GetViewportRenderTarget());
    g_Render.SetDrawColor(COLOR_BLACK);
    g_Render.BeginFrame();

    // render map tiles (ground/water by itself)
    g_Render.DrawRenderItems(g_RenderLists[LAYER_TILEMAP].items);

    // render decals over the ground
    g_Render.DrawRenderItems(g_RenderLists[LAYER_GND_DECAL].items);

    // render scene objects
    g_Render.DrawRenderItems(g_RenderLists[LAYER_ENTITY].items);

    if (g_GameData.bShowFog)
        g_Fog.Render();

    // render game UI elements
    g_Render.DrawRenderItems(g_RenderLists[LAYER_UI].items);

    // render debugging stuff
    if (g_GameData.dbgFlags)
    {
        pDbgRender_->Render(g_VisibleEntts[LAYER_ENTITY].entts,
                            GetVisibleTriggers(),
                            GetVisibleEnemies());
    }

    if (TEST_BIT(g_GameData.dbgFlags, R_DBG_AI_NAVIGATION))
        g_AIPathFinding.RenderDebug();

    // draw a rectangle around each selected entity to highlight it
    DrawHighlightSelectedEntts();

    g_Text.Render();

    g_Render.UnbindRenderTargets();

    //
    // render editor's panels
    //
    pImGuiLayer_->Begin();
    pUiEditor_->Render(g_Render.GetViewportRenderTarget());
    pImGuiLayer_->End();
}


//*****************************************************************************
//*****************************************************************************
// 
//                            PRIVATE HELPERS
// 
//*****************************************************************************
//*****************************************************************************

//---------------------------------------------------------
// Desc:  show a message box before closing the engine
// Ret:   true - continue work, false - exit
//---------------------------------------------------------
bool GameStateEditor::ShowClosingEngineMessageBox()
{
    const int defaultBtn = 1;   // 0 for cancel/no , 1 for ok/yes , 2 for no in yesnocancel

    int res = tinyfd_messageBox("Save?",
                                "Save current changes before closing?",
                                "yesnocancel",
                                "question",
                                defaultBtn);
    // cancel
    if (res == 0)
        return true;

    // yes - save
    if (res == 1)
    {
        assert(0 && "FIXME");
#if 0
        if (strcmp(levelName_, "sandbox") == 0)
        {
            tinyfd_messageBox("dude...", "You cannot save level as a sandbox, create another level!", "ok", "error", 1);
            return true;
        }
        else
        {
            SaveLevel();
            return false;
        }
#endif
    }

    // no - don't save
    else if (res == 2)
    {
        return false;
    }

    return true;
}

//---------------------------------------------------------
// Desc:  move selected entities in the editor using mouse
// Args:  newCenter - it will be a new center of a pivot entity (current mouse position)
// NOTE:  all the other selected entity will be shifted by a delta 
//        between pivot's old center and the new center
//---------------------------------------------------------
void GameStateEditor::ChangeSelectedEnttsPos(Vec2i newCenter)
{
    assert(pUiEditor_->IsAnyEnttSelected());

    const EntityID* ids = pUiEditor_->GetSelectedEnttsIds();
    const int pivotIdx  = pUiEditor_->GetSelectedEnttsPivotIdx();

    const EntityID pivotId = ids[pivotIdx];
    assert(pivotId != INVALID_ENTT_ID);

    // calculate offset
    const Entity* pivot = g_EnttMgr.GetEntt(pivotId);
    const Transform*  t = pivot->GetComponent<Transform>();
    const Vec2i      sz = t->GetWorldSize();
    const Vec2   halfSz = { (float)sz.w * 0.5f, (float)sz.h * 0.5f };

    const Vec2   oldPos = t->GetPos();
    const Vec2   newPos = { newCenter.x - halfSz.w, newCenter.y - halfSz.h };
    const Vec2   offset = Vec2Sub(newPos, oldPos);

    // move each selected entity
    for (int i = 0; i < pUiEditor_->GetNumSelectedEntts(); ++i)
    {
        Entity* pEntt = g_EnttMgr.GetEntt(ids[i]);
        pEntt->GetComponent<Transform>()->Translate(offset);
    }
}

//---------------------------------------------------------
// PICKING: narrow phase
// 1. render all the input entities into a specific temp render target
// 2. sample a target pixel color (from this temp render target) under the mouse cursor
// 3. sample a pixel color for each entity under the mouse cursor and compare it
//    with target pixel color
//---------------------------------------------------------
EntityID GetPickedEnttId(Entity* const* entities, 
                         const int numEntts, 
                         const Vec2 posW)
{
    assert(entities);
    assert(numEntts > 0);

    EntityID pickedEnttId = 0;
    bool bHasAnyWithSprite = false;

    //
    // define a size of the temp render target
    //
    Vec2 min = { FLT_MAX, FLT_MAX };
    Vec2 max = { FLT_MIN, FLT_MIN };

    for (int i = 0; i < numEntts; ++i)
    {
        const Entity* pEntt = entities[i];
        assert(pEntt);

        const Sprite* pSpr = pEntt->GetComponent<Sprite>();
        if (!pSpr)
            continue;


        bHasAnyWithSprite = true;

        const Recti& dst = pSpr->GetDstRect();

        if (dst.x0 < min.x) min.x = (float)dst.x0;
        if (dst.x1 > max.x) max.x = (float)dst.x1;
        if (dst.y0 < min.y) min.y = (float)dst.y0;
        if (dst.y1 > max.y) max.y = (float)dst.y1;
    }

    // no entt has a sprite (maybe we picked something like a collider or trigger)
    if (!bHasAnyWithSprite)
        return entities[0]->GetId();


    const Vec2i renderTargetSz = ToVec2i({ max.x - min.x, max.y - min.y });
    assert(renderTargetSz.w > 0 && renderTargetSz.h > 0);


    //
    // push input entities for rendering
    //
    const Vec2i iMin = { (int)min.x, (int)min.y };
    const eLayerType layer = entities[0]->GetLayer();

    // (abgr colors) use these to tint entities
    const uint32 targetColors[] = {
        0xFFFF0000,  // blue
        0xFF00FF00,  // green
        0xFF0000FF,  // red
        0xFF00FFFF,  // yellow
        0xFFFF00FF,  // magenta
        0xFFFFFF00,  // cyan
        0xFFFFFFFF,  // white
        0xFF808080,  // gray
        0xFF404040,  // dark Gray
        0xFFC0C0C0,  // silver
        0xFF0080FF,  // orange
        0xFF8000FF,  // purple
        0xFF008000,  // dark Green
        0xFF000080,  // dark Blue
        0xFF800000,  // dark Red
    };
    assert(numEntts <= ARRAY_SIZE(targetColors));

    // clear the render lists before pushing new items
    ClearRenderLists();

    for (int i = 0; i < numEntts; ++i)
    {
        const Entity* pEntt = entities[i];
        const Sprite* pSpr = pEntt->GetComponent<Sprite>();
        if (!pSpr)
            continue;

        assert((layer == pEntt->GetLayer()) && "all the input entities must belong to the same layer");

        // correct the destination position (to fit in the temp render target)
        Recti dst = pSpr->GetDstRect();
        dst.y0 -= iMin.y;
        dst.y1 -= iMin.y;

        // render the same entity 3 times in row (just shift it by X by 1 pixel)
        const int offX[] = {
            -iMin.x - 1,  // shift left
            -iMin.x,      // center image (original),
            -iMin.x + 1,  // shift right
        };

       

        for (int j = 0; j < ARRAY_SIZE(offX); ++j)
        {
            const Recti tmpDst = { dst.x0 + offX[j], dst.x1 + offX[j], dst.y0, dst.y1 };

            // render multiple times to make it to have a fucking desired tint
            for (int r = 0; r < 10; ++r)
            {
                PushItemToRenderList(layer,
                                     pSpr->GetTexId(),
                                     pSpr->GetSrcRect(),
                                     tmpDst,
                                     Color{ targetColors[i] },
                                     pSpr->GetFlipMode(),
                                     pSpr->GetZIndex());
            }
        }
    }

    //
    // create and bind a temporal render target
    //
    const Texture* pOldRT = g_Render.GetCurrentRenderTarget();
    //Texture* pRT = g_Render.CreateRenderTarget(renderTargetSz.w, renderTargetSz.h);

    Texture* pRT = nullptr;

    if (g_GameData.pRT == nullptr)
    {
        pRT = g_Render.CreateRenderTarget(renderTargetSz.w, renderTargetSz.h);
        g_GameData.pRT = pRT;
    }
    else
    {
        DestroyTexture((Texture*)g_GameData.pRT);
        pRT = g_Render.CreateRenderTarget(renderTargetSz.w, renderTargetSz.h);
        g_GameData.pRT = pRT;
    }

    g_Render.BindRenderTarget(pRT);
    g_Render.SetDrawColor(COLOR_BLACK);
    g_Render.BeginFrame();

    //
    // sort entities by Y and render them into temporal render target
    //
    SortRenderListItemsByY(layer);
    R_CollectRenderItemsTextures(layer);
    g_Render.DrawRenderItems(g_RenderLists[layer].items);
    ClearRenderLists();

    //
    // sample a 1x1 texel from the temp render target
    //
    const Mouse& m = GetMouseState();
    const int tx = m.px - iMin.x - (int)g_GameData.viewportPos.x;
    const int ty = m.py - iMin.y - (int)g_GameData.viewportPos.y;
    const SDL_Rect pixelRect{ tx, ty, 1, 1 };

    Uint32 pixel = 0;
    int res = SDL_RenderReadPixels(g_Render.GetRenderer(), &pixelRect, SDL_PIXELFORMAT_ABGR8888, &pixel, 4);
    if (res != 0)
    {
        LogErr(LOG, "can't get a pixel from render target: %s", SDL_GetError());
        return INVALID_ENTT_ID;
    }

    // release the temp render target
    //DestroyTexture(pRT);
    g_Render.BindRenderTarget(pOldRT);

    //
    // define which exact entity was picked
    //
    if (pixel == 0xFF000000)        // if black we have no picking
        return INVALID_ENTT_ID;

    for (size_t i = 0; i < numEntts; ++i)
    {
        // if two colors are near similar (both has red tint, or blue, etc.)
        const uint32 c = pixel & targetColors[i];
        if (c == pixel)
            return entities[i]->GetId();
    }

    return pickedEnttId;
}


//---------------------------------------------------------
// Desc:  change selection of entity on the scene (picking)
// Args:  posW   - position in world to test for picking
//        layer  - test entities which belongs only to this layer
// Ret:   ID of picked entity or 0 if no selection
//---------------------------------------------------------
EntityID GameStateEditor::PickEntt(const Vec2i posW, const eLayerType layer)
{
  
    // picking a tile of the map (ground) isn't allowed
    if (layer == LAYER_TILEMAP)
        return INVALID_ENTT_ID;

    //
    // PICKING: broad phase
    // (gather entities which boundings are intersected with input position)
    //
    Entity* entities[16]{ nullptr };
    int numEntts = 0;
    const EntityID fogId = g_Fog.GetId();

    for (Entity* pEntt : g_EnttMgr.GetEnttsByLayer(layer))
    {
        if (!pEntt)
            continue;

        const EntityID enttId = pEntt->GetId();

        // and prevent selection of some entities
        if (enttId == fogId)
            continue;

        // prevent selection of the hidden entity
        if (hiddenEntts_[0] != 0)
        {
            bool bNonPickable = false;

            for (size_t i = 0; i < ARRAY_SIZE(hiddenEntts_); ++i)
                bNonPickable |= (hiddenEntts_[i] == enttId);
            
            if (bNonPickable)
                continue;
        }

        // test picking
        const Transform* t = pEntt->GetComponent<Transform>();

        if (!CollisionRectPoint(t->GetRectiW(), posW))
            continue;
        
        entities[numEntts] = pEntt;
        numEntts++;
    }

    // no entity is picked
    if (numEntts == 0)
        return INVALID_ENTT_ID;

    //
    // PICKING: narrow phase (get exact picked entity)
    //
    return GetPickedEnttId(entities, numEntts, ToVec2(posW));
}


//---------------------------------------------------------
// handle mouse movement
//---------------------------------------------------------
void GameStateEditor::HandleMouseInputMove()
{
    if (!pUiEditor_->IsSceneViewportHovered())
        return;

    const Mouse& mouse = GetMouseState();
    Vec2i mousePos = { mouse.px, mouse.py };

    // this shit is done to adjust mouse position in world
    // if we scale down the world
    const int s = g_Render.GetDrawScale();
    if (s != 1)
    {
        mousePos.x *= s;
        mousePos.y *= s;
        mousePos.x -= (10 * s);
        mousePos.y -= (25 * s);
    }

    // calculate position of the mouse cursor in the world
    g_GameData.mousePosW.x = mousePos.x + GetCameraPos().x - g_GameData.viewportPos.x;
    g_GameData.mousePosW.y = mousePos.y + GetCameraPos().y - g_GameData.viewportPos.y;

               
    if (pUiEditor_->IsAnyModalWndOpened())
        return;

    switch (pUiEditor_->GetActiveEditor())
    {
        case EDITOR_PREFABS:
        case EDITOR_ENTITIES:
        {
            if (!pUiEditor_->IsAnyEnttSelected())
                return;

            // move the selected entity
            if (g_GameData.bStickEnttToMouse)
                ChangeSelectedEnttsPos(g_GameData.mousePosW);

            const EntityID* ids = pUiEditor_->GetSelectedEnttsIds();
            bool bUpdAiGrid = false;

            // only if any selected entt has a solid collider 
            // then we need to update AI grid
            for (int i = 0; i < pUiEditor_->GetNumSelectedEntts(); ++i)
            {
                Entity* pEntt = g_EnttMgr.GetEntt(ids[i]);
                const Collider* c = pEntt->GetComponent<Collider>();

                if (!c)
                    continue;

                if (!c->IsSolid())
                    continue;

                bUpdAiGrid = true;
                break;  // interrupt the for-loop
            }

            if (bUpdAiGrid && g_GameData.bStickEnttToMouse)
            {
                //UpdateObstaclesInAIGrid();
            }

            break;
        }
        case EDITOR_TILEMAP:
        {
            if (mouse.button[MOUSE_L].bDown)
                pUiEditor_->ModifyMapTile(g_GameData.mousePosW);
            break;
        }
    }
}

//---------------------------------------------------------
// handle pressing mouse left button
//---------------------------------------------------------
void GameStateEditor::HandleMousePressLMB()
{
    // prevent change pos of the cell cursor when mouse over the editor's window
    if (!pUiEditor_->IsSceneViewportHovered())
        return;

    if (pUiEditor_->IsAnyModalWndOpened())
        return;

    // if we clicked out of the scene
    if (g_GameData.mousePosW.x < 0 || g_GameData.mousePosW.y < 0)
        return;
               
    //
    // handle pressing according to the editor's current mode
    //
    switch (pUiEditor_->GetActiveEditor())
    {
        case EDITOR_TILEMAP:
        {
            // draw a map with selected tile
            if (GetMouseState().button[MOUSE_L].bPressed)
                pUiEditor_->ModifyMapTile(g_GameData.mousePosW);
            break;
        }

        case EDITOR_ENTITIES:   
        {
            // stop moving selected entities
            if (pUiEditor_->IsAnyEnttSelected() && g_GameData.bStickEnttToMouse)
            {
                g_GameData.bStickEnttToMouse = false;
                break;
            }

            // pick another entity
            const eLayerType selectableLayer = pUiEditor_->GetSelectableLayer();
            const EntityID pickedId = PickEntt(g_GameData.mousePosW, selectableLayer);

            // push/pop entity from list of selected entities
            if (IsKeyPressed(KEY_LSHIFT))
            {
                if (pUiEditor_->IsEnttSelected(pickedId))
                    pUiEditor_->DeselectEntt(pickedId);
                else
                    pUiEditor_->PushSelectedEntt(pickedId);
            }

            // select only a single entity (and deselect all the previous)
            else
            {
                pUiEditor_->SetSelectedEntt(pickedId);
            }
                        
            break;
        }

        // spawn an entity:
        // 1. select a prefab
        // 2. LCtrl + LMB onto the scene
        case EDITOR_PREFABS:    
        {
            // stop moving a selected entity 
            if (pUiEditor_->IsAnyEnttSelected() && g_GameData.bStickEnttToMouse)
            {
                g_GameData.bStickEnttToMouse = false;
                break;
            }

            if (!IsKeyPressed(KEY_LCTRL))
                break;

            // only when the scene viewport is hovered by mouse
            if (!pUiEditor_->IsSceneViewportHovered())
                break;

            // prevent creation of a new entity each frame
            if (bEntityCreated_)
                break;

            const Entity* pPrefab = pUiEditor_->GetSelectedPrefab();

            if (!pPrefab)
                break;

            Entity* pNewEntt = g_EnttMgr.Instantiate(pPrefab);

            // setup initial position of entity
            Transform* t = pNewEntt->GetComponent<Transform>();
            const Vec2i      sz = t->GetWorldSize();
            const Vec2i  offset = { sz.x >> 1, sz.y >> 1 };
            const Vec2i initPos = Vec2iSub(g_GameData.mousePosW, offset);
            t->SetPos(initPos);

            Sprite* pSpr = pNewEntt->GetComponent<Sprite>();
            if (pSpr)
            {
                // for animated sprites there can be glitch when the entity is invisible after creation
                // so force updating its sprite to make it visible
                pSpr->Update(1.0f);
            }

            bEntityCreated_ = true;
            //LogDbg(LOG, "Entitity (%s) is created!", pNewEntt->GetName());

            // set last created entity as active (selected)
            pUiEditor_->SetSelectedEntt(pNewEntt->GetId());

            break;
        }
    }
}

//---------------------------------------------------------
// handle all the input from keyboard
//---------------------------------------------------------
void GameStateEditor::HandleKeyboardInput(const int keyCode, const bool bRepeat)
{
    if (keyCode == KEY_ESCAPE)
    {
        g_GameData.bRunning = ShowClosingEngineMessageBox();
    }

    // Ctrl + S: save the level
    else if (IsKeyPressed(KEY_LCTRL) && (keyCode == KEY_S && !bRepeat))
    {
        g_EventMgr.PostEvent("SAVE_GAME", NO_DELAY, NO_ADDITIONAL_DATA);
    } 

    // Ctrl + D: duplicate the active (selected) entities;
    //           all the prev entities are deselected;
    //           all the new entities are selected now;
    else if (IsKeyPressed(KEY_LCTRL) && (keyCode == KEY_D && !bRepeat))
    {
        if (!pUiEditor_->IsAnyEnttSelected())
            return;

        g_GameData.bStickEnttToMouse = true;
               
        const EntityID* ids = pUiEditor_->GetSelectedEnttsIds();
        const int  numEntts = pUiEditor_->GetNumSelectedEntts();
        const int  pivotIdx = pUiEditor_->GetSelectedEnttsPivotIdx();
        int count = 0;

        EntityID newSelectedEntts[MAX_NUM_SELECTED_ENTTS];

        for (int i = 0; i < numEntts; ++i)
        {
            // prevent copying of the player
            if (ids[i] == g_EnttMgr.GetPlayerId())
                continue;

            const Entity* pEnttSrc = g_EnttMgr.GetEntt(ids[i]);
            const Entity* pEntt = g_EnttMgr.Instantiate(pEnttSrc);

            // will set these entities as selected
            newSelectedEntts[count++] = pEntt->GetId();
        }

        // select duplicated entities
        pUiEditor_->SetSelectedEntts(newSelectedEntts, count);
        pUiEditor_->SetPivot(newSelectedEntts[pivotIdx]);
    }

    // (G - grab) selected entities will stick to the mouse so we can move them
    else if (keyCode == KEY_G && !bRepeat)
    {
        if (pUiEditor_->IsAnyEnttSelected())
            g_GameData.bStickEnttToMouse = true;
    }

    else if (keyCode == KEY_H && !bRepeat)
    {
        // hide all the selected entities
        if (!IsKeyPressed(KEY_LALT))
        {
            if (!pUiEditor_->IsAnyEnttSelected())
                return;

            if (hiddenEntts_[MAX_NUM_HIDDEN_ENTTS - 1] != 0)
            {
                LogErr(LOG, "can't hide one more entity (limit: %d)", MAX_NUM_HIDDEN_ENTTS);
                return;
            }

            const EntityID* ids = pUiEditor_->GetSelectedEnttsIds();
            const int numEntts = pUiEditor_->GetNumSelectedEntts();

            for (int i = 0; i < numEntts; ++i)
            {
                Entity* pEntt = g_EnttMgr.GetEntt(ids[i]);
                Sprite* pSpr = pEntt->GetComponent<Sprite>();
                if (!pSpr)
                    continue;

                // hide entt
                pSpr->SetShow(false);

                // push this entity into the hidden entities list
                for (size_t i = 0; i < MAX_NUM_HIDDEN_ENTTS; ++i)
                {
                    if (hiddenEntts_[i] == 0)
                    {
                        hiddenEntts_[i] = pEntt->GetId();
                        break;  // interrupt the for-loop
                    }
                }
            }

            // deselect all the selected entities
            pUiEditor_->SetSelectedEntt(0);

            g_GameData.bStickEnttToMouse = false;
        }

        // show all the hidden entities
        else
        {
            for (size_t i = 0; i < MAX_NUM_HIDDEN_ENTTS; ++i)
            {
                if (hiddenEntts_[i] == 0)
                    break;  // interrupt the for-loop

                Entity* pEntt = g_EnttMgr.GetEntt(hiddenEntts_[i]);
                Sprite* pSpr = pEntt->GetComponent<Sprite>();
                if (pSpr)
                    pSpr->SetShow(true);
            }

            memset(hiddenEntts_, 0, sizeof(hiddenEntts_));
        }
    }

    // switch back to the gameplay
    else if (keyCode == KEY_F1 && !bRepeat)
    {
        EventData data;
        data.ix = MODE_GAME;
        g_EventMgr.PostEvent("SWITCH_GAME_STATE", NO_DELAY, &data);
    }

    // toggle free fly mode
    else if (keyCode == KEY_F2 && !bRepeat)
    {
        g_GameData.bNoClip = ~g_GameData.bNoClip;
    }

    // delete all the selected entities
    else if (keyCode == KEY_DELETE && !bRepeat)
    {
        if (!pUiEditor_->IsAnyEnttSelected())
            return;

        // push each selected entity for removing
        const EntityID* ids = pUiEditor_->GetSelectedEnttsIds();
        const int numEntts = pUiEditor_->GetNumSelectedEntts();

        for (int i = 0; i < numEntts; ++i)
            g_EnttMgr.SetToRemove(g_EnttMgr.GetEntt(ids[i]));

        // deselect all the selected entities
        pUiEditor_->SetSelectedEntt(0);
    }

    // make the world visually smaller
    else if (IsKeyPressed(KEY_LALT))
    {
        // scene will be rendered 1,2,4,8 times smaller
        if      (keyCode == KEY_1)  g_Render.SetDrawScale(1);
        else if (keyCode == KEY_2)  g_Render.SetDrawScale(2);
        else if (keyCode == KEY_3)  g_Render.SetDrawScale(4);
        else if (keyCode == KEY_4)  g_Render.SetDrawScale(8);
    }
}

//---------------------------------------------------------
// 1. draw highlighters (rectables) around each selected entt 
// 2. draw a box to highlight a map cell which is currently hovered by mouse
//---------------------------------------------------------
void GameStateEditor::DrawHighlightSelectedEntts()
{
    if (pUiEditor_->IsAnyEnttSelected())
    {
        pDbgRender_->RenderEditorSelectedEnttsCursors(
            pUiEditor_->GetSelectedEnttsIds(),
            pUiEditor_->GetNumSelectedEntts(),
            pUiEditor_->GetSelectedEnttsPivotIdx());
    }

    // draw a rectangle to highlight hovered map's cell
    if (pUiEditor_->GetActiveEditor() == EDITOR_TILEMAP)
    {
        const int hoveredMapCellIdxX = { (g_GameData.mousePosW.x) / MAP_CELL_SIZE };
        const int hoveredMapCellIdxY = { (g_GameData.mousePosW.y) / MAP_CELL_SIZE };

        const int x0 = hoveredMapCellIdxX * MAP_CELL_SIZE - GetCameraPos().x;
        const int y0 = hoveredMapCellIdxY * MAP_CELL_SIZE - GetCameraPos().y;
        const int x1 = x0 + MAP_CELL_SIZE;
        const int y1 = y0 + MAP_CELL_SIZE;

        g_Render.SetDrawColor(COLOR_RED);
        g_Render.DrawRect(x0, y0, x1, y1);
    }
}