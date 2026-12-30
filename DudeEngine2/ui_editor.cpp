/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:   ui_editor.cpp
    Desc:       editor's main class
    Created:    13.05.2026 by DimaSkup
\**********************************************************************************/
#include "ui_editor.h"
#include "mem_helpers.h"
#include "math_helpers.h"
#include "ui_facade_engine.h"
#include "ui_editor_tilemap.h"
#include "ui_editor_entts.h"
#include "ui_noise_gen.h"
#include "game_data.h"
#include "entity.h"
#include "texture.h"
#include "collision.h"
#include "file_sys.h"
#include "color.h"
#include "input.h"
#include "camera.h"

#include "ui_ed_state.h"
#include "ui_utils.h"

#include <assert.h>
#include <imgui.h>
#include <imgui_internal.h>


//---------------------------------------------------------
// default constructor
//---------------------------------------------------------
UI_Editor::UI_Editor()
{
    memset(&g_EditorState, 0, sizeof(g_EditorState));

    g_EditorState.bGrabbingEntt     = false;

    pTilemapEd_ = new UI_EditorTilemap();
    pEnttsEd_   = new UI_EditorEntts();
    pNoiseGen_  = new UI_NoiseGen();
}

//---------------------------------------------------------
// destructor
//---------------------------------------------------------
UI_Editor::~UI_Editor()
{
    SafeDelete(pTilemapEd_);
    SafeDelete(pEnttsEd_);
    SafeDelete(pNoiseGen_);
}

//---------------------------------------------------------
// render editor panels onto the screen
//---------------------------------------------------------
void UI_Editor::Render(Texture* pSceneViewport)
{
    RenderViewport(pSceneViewport);
    RenderEdPanels();
}

//---------------------------------------------------------
// render the game viewport (so we will see the scene)
//---------------------------------------------------------
void UI_Editor::RenderViewport(Texture* pSceneViewport)
{
    assert(pSceneViewport);

    ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoScrollbar);

    const ImGuiWindow* window = ImGui::GetCurrentWindow();
    const ImVec2       winMin = window->ContentRegionRect.Min;
    const ImVec2       winMax = window->ContentRegionRect.Max;
    const ImVec2        winSz = ImGui::GetWindowSize();

    // save viewport params for later use in editors
    g_GameData.viewportPos  = { (int)winMin.x, (int)winMin.y };
    g_GameData.viewportSize = { (int)winSz.x,  (int)winSz.y };

    // is viewport hovered by mouse cursor?
    const Rect  winRect = { winMin.x, winMax.x, winMin.y, winMax.y };
    const Mouse&      m = GetMouseState();
    const Vec2 mousePos = ToVec2({ m.px, m.py });
    g_EditorState.bSceneViewportHovered = CollisionRectPoint(winRect, mousePos);

    // render viewport image
    const ImVec2 imgSz = ImVec2(pSceneViewport->w, pSceneViewport->h);
    ImGui::Image((ImTextureID)pSceneViewport->pTex, imgSz);

    ImGui::End();
}

//---------------------------------------------------------
// render a window with editor's panels
//---------------------------------------------------------
void UI_Editor::RenderEdPanels()
{
    ImGui::Begin("Editor");

    if (ImGui::BeginTabBar("EditorTabs", ImGuiTabBarFlags_None))
    {
        if (ImGui::BeginTabItem("Scene"))
        {
            g_EditorState.activeEditorType = EDITOR_SCENE;
            DrawEnttsSceneHierarchy();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Debug"))
        {
            g_EditorState.activeEditorType = EDITOR_DEBUG;
            DrawDebugEd();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Tilemap"))
        {
            g_EditorState.activeEditorType = EDITOR_TILEMAP;
            pTilemapEd_->Render();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Prefabs"))
        {
            g_EditorState.activeEditorType = EDITOR_PREFABS;
            pEnttsEd_->RenderPrefabs();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Entity"))
        {
            g_EditorState.activeEditorType = EDITOR_ENTITIES;
            pEnttsEd_->RenderEnttData();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Noise"))
        {
            g_EditorState.activeEditorType = EDITOR_NOISE;
            pNoiseGen_->Draw();
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::End();
}

//---------------------------------------------------------
// render debug control fields
//---------------------------------------------------------
void UI_Editor::DrawDebugEd()
{
    if (ImGui::BeginChild("Debug"))
    {
        assert(g_pFacadeEngine);

        DrawCommonInfo();
        DrawPlayerInfo();
  
        if (ImGui::TreeNode("Level"))
        {
            DrawModalWndCreateLevel();
            DrawModalWndLoadLevel();

            ImGui::TreePop();
            ImGui::Separator();
        }

        DrawFogControl();
        DrawCameraControl();
        DrawRenderingControl();
        DrawLocalesControl();

        if (ImGui::TreeNode("AI"))
        {
            ImGui::TreePop();
            ImGui::Separator();
        }
    }
    ImGui::EndChild();
}

//---------------------------------------------------------
// 1. deselect all the prev selected entities;
// 2. select only a single entity / multiple entities by input ID;
// 
// NOTE: pass 0 to just DESELECT all the currently selected entities;
//---------------------------------------------------------
void UI_Editor::SetSelectedEntt(const EntityID id)
{
    g_pFacadeEngine->SelectEntt(id);
}

void UI_Editor::SetSelectedEntts(const EntityID* ids, const int count)
{
    g_pFacadeEngine->SelectEntts(ids, count);
}

//---------------------------------------------------------
// setup a pivot entity for the set of all the currently selected entities;
// (if this entity haven't been selected before we select it and then set as a pivot)
//---------------------------------------------------------
void UI_Editor::SetPivot(const EntityID id)
{
    if (!IsEnttSelected(id))
    {
        PushSelectedEntt(id);
        return;
    }

    EntityID* ids = g_EditorState.selectedEnttsIds;

    for (int i = 0; i < MAX_NUM_SELECTED_ENTTS; ++i)
    {
        if (ids[i] == id)
        {
            g_EditorState.selectedEnttsPivotIdx = i;
            return;
        }
    }

    LogErr(LOG, "failed to set a pivot (%d)", id);
}

//---------------------------------------------------------
// push another selected entity, this entity becames a pivot (active)
//---------------------------------------------------------
void UI_Editor::PushSelectedEntt(const EntityID id)
{
    EntityID* ids = g_EditorState.selectedEnttsIds;

    
    for (int i = 0; i < MAX_NUM_SELECTED_ENTTS; ++i)
    {
        // this entity is already selected
        if (ids[i] == id)
            return;

        // we have a free space for input ID
        if (ids[i] == 0)
        {
            ids[i] = id;
            g_EditorState.selectedEnttsPivotIdx = (uint8)i;
            return;
        }
    }

    LogErr(LOG, "no free place for ID: already overcome the limit of %d selected entities", MAX_NUM_SELECTED_ENTTS);
}

//---------------------------------------------------------
// deselect entity by input ID
//---------------------------------------------------------
void UI_Editor::DeselectEntt(const EntityID id)
{
    EntityID* ids = g_EditorState.selectedEnttsIds;
    int idx = 0;

    // find idx of entt ID
    for (int i = 0; i < MAX_NUM_SELECTED_ENTTS; ++i)
    {
        if (ids[i] == id)
        {
            idx = i;

            if (idx == g_EditorState.selectedEnttsPivotIdx)
                g_EditorState.selectedEnttsPivotIdx = 0;

            else if (idx < g_EditorState.selectedEnttsPivotIdx)
                g_EditorState.selectedEnttsPivotIdx--;

            break;  // interrupt the for-loop
        }
    }

    // shift left all the rest ids
    for (; idx < MAX_NUM_SELECTED_ENTTS - 1; ++idx)
    {
        ids[idx] = ids[idx + 1];
    }

    ids[MAX_NUM_SELECTED_ENTTS - 1] = 0;
}

//---------------------------------------------------------
// is entity by input ID currently selected (picked) in the editor?
//---------------------------------------------------------
bool UI_Editor::IsEnttSelected(const EntityID id) const
{
    EntityID* ids = g_EditorState.selectedEnttsIds;

    for (int i = 0; i < MAX_NUM_SELECTED_ENTTS; ++i)
    {
        if (ids[i] == id)
            return true;
    }

    return false;
}

//---------------------------------------------------------
// is any entity currently selected (picked) in the editor?
//---------------------------------------------------------
bool UI_Editor::IsAnyEnttSelected() const
{
    return g_EditorState.selectedEnttsIds[0] != INVALID_ENTT_ID;
}

//---------------------------------------------------------
// Desc:  get IDs (array) of entities which are currently selected in the editor
//---------------------------------------------------------
const EntityID* UI_Editor::GetSelectedEnttsIds() const
{
    return g_EditorState.selectedEnttsIds;
}

//---------------------------------------------------------
// return a number of the currenly selected entities
//---------------------------------------------------------
int UI_Editor::GetNumSelectedEntts() const
{
    const EntityID* ids = g_EditorState.selectedEnttsIds;
    int count = 0;

    for (int i = 0; i < MAX_NUM_SELECTED_ENTTS; ++i)
        count += (ids[i] != 0);

    return count;
}

//---------------------------------------------------------
// get index of a pivot entity
//---------------------------------------------------------
int UI_Editor::GetSelectedEnttsPivotIdx() const
{
    return (int)g_EditorState.selectedEnttsPivotIdx;
}

//---------------------------------------------------------
// get a ptr to the currently selected prefab
//---------------------------------------------------------
const Entity* UI_Editor::GetSelectedPrefab() const
{
    return pEnttsEd_->GetSelectedPrefab();
}

//---------------------------------------------------------
// return a type of the currently active editor (tilemap editor, entts editor, etc.)
//---------------------------------------------------------
eEditorType UI_Editor::GetActiveEditor() const
{
    return (eEditorType)g_EditorState.activeEditorType;
}

//---------------------------------------------------------
// enable/disable moving the selected entity using mouse
//---------------------------------------------------------
void UI_Editor::SetGrabbingEntt(const bool onOff)
{
    g_EditorState.bGrabbingEntt = onOff;
}

//---------------------------------------------------------
// is the scene viewport currently hovered by mouse?
//---------------------------------------------------------
bool UI_Editor::IsSceneViewportHovered() const
{
    return g_EditorState.bSceneViewportHovered;
}

#if 0
//---------------------------------------------------------
// enable/disable camera's free fly
//---------------------------------------------------------
void UI_Editor::ToggleCameraNoClip() const
{
    g_EditorState.bNoClipMode = ~g_EditorState.bNoClipMode;
}

//---------------------------------------------------------
// are we in the "no clip" (camera free fly) mode?
//---------------------------------------------------------
bool UI_Editor::IsCameraNoClip() const
{
    return g_EditorState.bNoClipMode;
}
#endif

//---------------------------------------------------------
// get the only layer which is allowed for selection
//---------------------------------------------------------
eLayerType UI_Editor::GetSelectableLayer() const
{
    return pEnttsEd_->GetSelectableLayer();
}

//---------------------------------------------------------
// return true if any modal window is currently opened in the editor
//---------------------------------------------------------
bool UI_Editor::IsAnyModalWndOpened() const
{
    return g_EditorState.bOpenedModalWnd;
}

//---------------------------------------------------------
// Desc:  1. render the editor cursor around another map cell according to input pos
//        2. change a tile on the map texture for map cell
//---------------------------------------------------------
void UI_Editor::ModifyMapTile(Vec2i pos)
{
    const Vec2i numCells = g_pFacadeEngine->GetMapNumCells();

    Vec2i cellIdx;
    cellIdx.x = Clamp(pos.x / MAP_CELL_SIZE, 0, numCells.x - 1);
    cellIdx.y = Clamp(pos.y / MAP_CELL_SIZE, 0, numCells.y - 1);

    // setup a tile (texture) for map's cell
    const Vec2i tileIdx = pTilemapEd_->GetSelectedTileIdx();
    g_pFacadeEngine->SetMapTile(tileIdx, cellIdx);
}

//---------------------------------------------------------
// draw engine/game/world state
//---------------------------------------------------------
void UI_Editor::DrawCommonInfo()
{
    const GameData& data = g_GameData;
    const ImGuiIO&    io = ImGui::GetIO();
    const Mouse&   mouse = GetMouseState();

    ImGui::Text("Level: %s", g_pFacadeEngine->GetGameLevelName());
    ImGui::Text("FPS: %.1f", io.Framerate);
    ImGui::Text("Frame time: %.3f ms", 1000.0f / io.Framerate);

    ImGui::Separator();

    ImGui::Text("Render stats:");
    for (int i = 0; i < NUM_LAYERS; ++i)
    {
        const uint numRenderedItems = g_pFacadeEngine->GetNumRenderItems(eLayerType(i));
        ImGui::Text("Rendered %s elems: %u", s_LayerNames[i], numRenderedItems);
    }

    ImGui::Text("Window size: %dx%d",      data.wndSize.w,    data.wndSize.y);
    ImGui::Text("Mouse window pos: %d:%d", mouse.px,          mouse.py);
    ImGui::Text("Mouse world pos: %d:%d",  data.mousePosW.x,  data.mousePosW.y);
    ImGui::Text("Camera world pos: %d:%d", GetCameraPos().x,  GetCameraPos().y);
    ImGui::Text("World size: %d:%d",       data.iWorldSize.w, data.iWorldSize.h);

    ImGui::Separator();
}

//---------------------------------------------------------
// draw field for controlling player related props
//---------------------------------------------------------
void UI_Editor::DrawPlayerInfo()
{
    if (ImGui::TreeNode("Player Info"))
    {
        GameData& s = g_GameData;
        bool bState = false;

        ImGui::Text("Player pos: %.1f, %.1f", s.playerPos.x, s.playerPos.y);

        bState = s.bPlayerInvisibleToEnemy;
        if (ImGui::Checkbox("Player invisible to enemy", &bState))
            s.bPlayerInvisibleToEnemy = bState;

        bState = s.bPlayerImmortal;
        if (ImGui::Checkbox("Player is immortal", &bState))
            s.bPlayerImmortal = bState;

        ImGui::TreePop();
        ImGui::Separator();
    }
}

//---------------------------------------------------------
// draw editor's fields to modify the fog state
//---------------------------------------------------------
void UI_Editor::DrawFogControl()
{
    if (ImGui::TreeNode("Fog"))
    {
        const EntityID fogId = g_pFacadeEngine->GetEnttId("fog");
        bool bState = false;

        if (fogId == INVALID_ENTT_ID)
            return;

        // show/hide
        bState = g_GameData.bShowFog;
        if (ImGui::Checkbox("Show fog", &bState))
            g_GameData.bShowFog = bState;

        // setup color
        Color c = g_pFacadeEngine->GetEnttColor(fogId);
        const ImVec4 fogColor = ImGui::ColorConvertU32ToFloat4(c.rgba);

        if (ImGui::ColorEdit4("Color", (float*)&fogColor))
        {
            c.rgba = ImGui::ColorConvertFloat4ToU32(fogColor);
            g_pFacadeEngine->SetEnttColor(fogId, c);
        }

        // setup transformation
        Vec2 pos = { 0,0 };
        Vec2i sz = { 0,0 };
        Vec2 vel = { 0,0 };
        int scale = 0;

        g_pFacadeEngine->GetEnttTransform(fogId, pos, sz, scale);
        g_pFacadeEngine->GetEnttVelocity(fogId, vel);

        if (ImGui::DragFloat2("position", &pos.x) && pos.x > 0 && pos.y > 0)
            g_pFacadeEngine->SetEnttPos(fogId, pos);

        if (ImGui::DragFloat2("velocity", &vel.x))
            g_pFacadeEngine->SetEnttVelocity(fogId, vel);

        if (ImGui::DragInt2("size", &sz.w) && sz.w > 0 && sz.h > 0)
            g_pFacadeEngine->SetEnttLocalSize(fogId, sz);

        if (ImGui::DragInt("scale", &scale) && scale > 0)
            g_pFacadeEngine->SetEnttScale(fogId, scale);

        ImGui::TreePop();
        ImGui::Separator();
    }
}

//---------------------------------------------------------
// draw fields for setup camera's properties
//---------------------------------------------------------
void UI_Editor::DrawCameraControl() 
{
    GameData& s = g_GameData;

    if (ImGui::TreeNode("Camera"))
    {
        bool bState = false; 

        ImGui::Text("Camera pos: %d:%d",  GetCameraPos().x, GetCameraPos().y);
        ImGui::Text("Camera size: %d:%d", GetCameraSize().w, GetCameraSize().h);

        Vec2i pad = GetCameraPadding();
        if (ImGui::DragInt2("Camera padding:", &pad.x))
            SetCameraPadding(pad);

        float shakeInc = GetCameraShakeIncrement();
        if (ImGui::DragFloat("Shake increment", &shakeInc, 0.01f))
            SetCameraShakeIncrement(shakeInc);

        float shakeAngle = GetCameraShakeMaxAngle();
        if (ImGui::DragFloat("Shake max angle", &shakeAngle, 0.01f))
            SetCameraShakeMaxAngle(shakeAngle);

        float shakeOffsetMaxMag = GetCameraShakeMaxOffsetMag();
        if (ImGui::DragFloat("Shake max offset", &shakeOffsetMaxMag, 0.01f))
            SetCameraShakeMaxOffsetMag(shakeOffsetMaxMag);

        float avgWeight = GetCameraAsymptoticAvgWeight();
        if (ImGui::DragFloat("Asymptotic avg weight", &avgWeight, 0.01f))
            SetCameraAsymptoticAvgWeight(avgWeight);

        bState = IsCameraShaking();
        if (ImGui::Checkbox("Shaking", &bState))
            EnableCameraShaking(bState);

        bState = IsCameraSmoothMove();
        if (ImGui::Checkbox("Smooth move", &bState))
            EnableCameraSmoothMove(bState);
        
        ImGui::TreePop();
        ImGui::Separator();
    }
}

//---------------------------------------------------------
// enable/disable rendering of layers and other stuff
//---------------------------------------------------------
void UI_Editor::DrawRenderingControl() 
{
    if (ImGui::TreeNode("Rendering layers and layout"))
    {
        uint32& flags = g_GameData.dbgFlags;

        bool bState = TEST_BIT(flags, R_DBG_COLLIDERS);
        if (ImGui::Checkbox("Show colliders", &bState))
            TOGGLE_BIT(flags, R_DBG_COLLIDERS);

        bState = TEST_BIT(flags, R_DBG_TRIGGERS);
        if (ImGui::Checkbox("Show triggers", &bState))
            TOGGLE_BIT(flags, R_DBG_TRIGGERS);

        bState = TEST_BIT(flags, R_DBG_SCREEN_GRID);
        if (ImGui::Checkbox("Show screen grid", &bState))
            TOGGLE_BIT(flags, R_DBG_SCREEN_GRID);

        bState = TEST_BIT(flags, R_DBG_ATTACK_RANGE);
        if (ImGui::Checkbox("Show attack range", &bState))
            TOGGLE_BIT(flags, R_DBG_ATTACK_RANGE);

        bState = TEST_BIT(flags, R_DBG_VISIBILITY_RANGE);
        if (ImGui::Checkbox("Show visibility ranges", &bState))
            TOGGLE_BIT(flags, R_DBG_VISIBILITY_RANGE);

        bState = TEST_BIT(flags, R_DBG_AI_NAVIGATION);
        if (ImGui::Checkbox("Show AI grid", &bState))
            TOGGLE_BIT(flags, R_DBG_AI_NAVIGATION);


        for (int i = 0; i < NUM_LAYERS; ++i)
        {
            char label[32];
            bool bShow = g_pFacadeEngine->IsShowLayer(eLayerType(i));

            snprintf(label, sizeof(label), "Show layer: %s", s_LayerNames[i]);

            if (ImGui::Checkbox(label, &bShow))
                g_pFacadeEngine->SetShowLayer(eLayerType(i), bShow);
        }

        ImGui::TreePop();
        ImGui::Separator();
    }
}

//---------------------------------------------------------
// selectable list of available locales
//---------------------------------------------------------
void UI_Editor::DrawLocalesControl() 
{
    if (ImGui::TreeNode("Locales"))
    {
        const char*  currLocale      = g_pFacadeEngine->GetCurrLocale();
        const char** availLocales    = g_pFacadeEngine->GetAvailLocales();
        const size_t numAvailLocales = g_pFacadeEngine->GetNumAvailLocales();
            
        for (size_t i = 0; i < numAvailLocales; ++i)
        {
            const char* locale = availLocales[i];
            bool     bSelected = (strcmp(locale, currLocale) == 0);

            if (ImGui::Selectable(locale, &bSelected))
            {
                if (strcmp(locale, currLocale) != 0)
                {
                    g_pFacadeEngine->SetLocale(availLocales[i]);
                }
            }
        }

        ImGui::TreePop();
        ImGui::Separator();
    }
}

//---------------------------------------------------------
// open a modal window for creation a new empty level
//---------------------------------------------------------
void UI_Editor::DrawModalWndCreateLevel()
{
    if (ImGui::Button("Create new level"))
        ImGui::OpenPopup("create_new_level");

    // always center this window when appearing
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    // open a MODAL window
    if (ImGui::BeginPopupModal("create_new_level", NULL, ImGuiWindowFlags_AlwaysAutoResize))
    {
        static char levelName[32]{ '\0' };
        
        ImGui::InputText("new level name", levelName, sizeof(levelName));

        if (ImGui::Button("Create"))
        {
            if (levelName[0] != '\0')
            {
                g_pFacadeEngine->SaveLevel();
                g_pFacadeEngine->CreateLevel(levelName);
                levelName[0] = '\0';
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();

        if (ImGui::Button("Cancel"))
        {
            levelName[0] = '\0';
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

//---------------------------------------------------------
// open modal window for loading another game level
//---------------------------------------------------------
void UI_Editor::DrawModalWndLoadLevel()
{
    if (ImGui::Button("Load level"))
        ImGui::OpenPopup("load_level");

    // always center this window when appearing
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    // open a MODAL window
    if (ImGui::BeginPopupModal("load_level", NULL, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text("Select a level to load");

        static int itemSelectedIdx = -1;
        static bool bShowErrMsg = false;
        int itemIdx = 0;
        char dirName[64];
        char selectedLevel[64];
        dirName[0] = '\0';
        selectedLevel[0] = '\0';


        if (bShowErrMsg)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4({ 1.0f, 0.0f, 0.0f, 1.0f })));
            ImGui::Text("ERROR: You must select a level first!");
            ImGui::PopStyleColor();
        }

        //
        // render a list of levels to select
        //
        if (ImGui::BeginListBox("##game_levels_list"))
        {
            FileSys::OpenDir(PATH_LEVELS_DIR);

            while (FileSys::GetNextDirName(dirName))
            {
                if (dirName[0] == '\0' || dirName[0] == '.')
                    continue;

                // level's directory name is the same as level's name by itself
                const bool bSelected = (itemSelectedIdx == itemIdx);

                if (ImGui::Selectable(dirName, bSelected))
                    itemSelectedIdx = itemIdx;

                if (bSelected)
                {
                    ImGui::SetItemDefaultFocus();
                    strncpy(selectedLevel, dirName, sizeof(selectedLevel));
                }

                ++itemIdx;
            }

            FileSys::CloseDir();
            ImGui::EndListBox();
        }
        
        // load selected level
        if (ImGui::Button("Load"))
        {
            if (selectedLevel[0] != '\0')
            {
                itemSelectedIdx = -1;
                bShowErrMsg = false;
                g_pFacadeEngine->LoadLevel(selectedLevel);
                ImGui::CloseCurrentPopup();
            }
            else
            {
                bShowErrMsg = true;
            }
        }

        ImGui::SameLine();

        // cancel selection, closes modal window
        if (ImGui::Button("Cancel"))
        {
            itemSelectedIdx = -1;
            bShowErrMsg = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

//---------------------------------------------------------
// render lists of entities split by layers
//---------------------------------------------------------
void UI_Editor::DrawEnttsSceneHierarchy()
{
    if (ImGui::BeginChild("SceneHierarchy"))
    {
        for (int i = 0; i < NUM_LAYERS; ++i)
        {
            if (ImGui::CollapsingHeader(s_LayerNames[i]))
            {
                const cvector<Entity*>& entts = g_pFacadeEngine->GetEnttsByLayer(eLayerType(i));

                // tilemaps we setup separately
                if (i != LAYER_TILEMAP)
                {
                    DrawEnttsSelectableList(entts.data(), (uint)entts.size());
                }
                else
                {
                    // just text list
                    for (const Entity* pEntt : entts)
                        ImGui::Text(pEntt->GetName());
                }
            }
        }
    }
    ImGui::EndChild();
}

//---------------------------------------------------------
// draw entities selectable list;
// when you click on list element we focus the camera on related entity in the editor
//---------------------------------------------------------
void UI_Editor::DrawEnttsSelectableList(Entity** entts, const uint numEntts)
{
    if (numEntts == 0)
    {
        ImGui::Text("no entity on the scene belongs to this layer, yet");
        return;
    }

    for (index i = 0; i < numEntts; ++i)
    {
        bool bSelected = (entts[i]->GetId() == g_EditorState.selectedEnttsIds[0]);

        if (ImGui::Selectable(entts[i]->GetName(), &bSelected))
        {
            g_pFacadeEngine->SelectEntt(entts[i]->GetId());
            g_pFacadeEngine->FocusCameraOnEntt(entts[i]->GetId());
         
            // always switch to noclip when select any entt in the list
            g_GameData.bNoClip = true;
        }
    }
}
