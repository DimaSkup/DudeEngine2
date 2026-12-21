/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:   ui_editor.h
    Desc:       editor's main class
    Created:    13.05.2026 by DimaSkup
\**********************************************************************************/
#ifndef UI_EDITOR_H
#define UI_EDITOR_H

#include "types.h"
#include "vec2.h"

//---------------------------------------------------------
// forward declarations (pointer use only)
//---------------------------------------------------------
class UI_EditorTilemap;
class UI_EditorEntts;
class UI_NoiseGen;
class Entity;
struct Texture;

//---------------------------------------------------------
// enumeration of editors types
//---------------------------------------------------------
enum eEditorType
{
    EDITOR_SCENE,
    EDITOR_DEBUG,
    EDITOR_TILEMAP,
    EDITOR_PREFABS,
    EDITOR_ENTITIES,
    EDITOR_NOISE,

    NUM_EDITOR_TYPES,
};

//---------------------------------------------------------
// class name:  UI_Editor
//---------------------------------------------------------
class UI_Editor
{
public:
    UI_Editor();
    ~UI_Editor();

    void            Render(Texture* pSceneViewport);
    void            RenderViewport(Texture* pSceneViewport);
    void            RenderEdPanels();
                  
    void            SetSelectedEntt(const EntityID id);
    void            SetSelectedEntts(const EntityID* ids, const int count);
    void            SetPivot(const EntityID id);
    void            PushSelectedEntt(const EntityID id);
    void            DeselectEntt(const EntityID id);
    bool            IsEnttSelected(const EntityID id) const;
    bool            IsAnyEnttSelected() const;
    const EntityID* GetSelectedEnttsIds() const;
    int             GetNumSelectedEntts() const;
    int             GetSelectedEnttsPivotIdx() const;

    const Entity*   GetSelectedPrefab() const;
    eLayerType      GetSelectableLayer() const;

    void            ModifyMapTile(Vec2i mouseWorldPos);

    eEditorType     GetActiveEditor() const;
    void            SetGrabbingEntt(const bool onOff);

    bool            IsSceneViewportHovered() const;

#if 0
    void            ToggleCameraNoClip() const;
    bool            IsCameraNoClip() const;
#endif
                    
    bool            IsAnyModalWndOpened() const;

private:
    void            DrawDebugEd();
                    
    void            DrawModalWndCreateLevel();
    void            DrawModalWndLoadLevel();
                    
    void            DrawCommonInfo();
    void            DrawPlayerInfo();
    void            DrawFogControl();
    void            DrawCameraControl();
    void            DrawRenderingControl();
    void            DrawLocalesControl();
                    
    void            DrawEnttsSceneHierarchy();
    void            DrawEnttsSelectableList(Entity** entts, const uint numEntts);

private:
    UI_EditorTilemap* pTilemapEd_;
    UI_EditorEntts*   pEnttsEd_;
    UI_NoiseGen*      pNoiseGen_;
};

#endif

