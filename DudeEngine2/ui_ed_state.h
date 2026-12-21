/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:   ui_ed_state.h
    Desc:       editor's states
    Created:    29.10.2026 by DimaSkup
\**********************************************************************************/
#pragma once

#include "types.h"

struct EditorState
{
    // array of currently selected entities (if 0 then no entity is selected)
    EntityID selectedEnttsIds[MAX_NUM_SELECTED_ENTTS];

    uint32 bGrabbingEntt            : 1;        // are we currently moving the selected entities
    uint32 bSceneViewportHovered    : 1;        // is the scene viewport currently hovered by mouse?
    //uint32 bNoClipMode              : 1;        // camera free fly (not sticked to the player)
    uint32 bOpenedModalWnd          : 1;        // some editor's modal window is opened, so we want to block any actions outside this window (changing tilemaps, picking another entts, etc.)

    uint16 hoveredMapCellIdxX;                  // index of map's cell by X and Y
    uint16 hoveredMapCellIdxY;

    uint8  selectedEnttsPivotIdx;               // index of the pivot entity (from arr of selected entts)

    uint8 activeEditorType;                     // which type of editor is currently active?
                                                // for details look at enumeration `eEditorType`
};

// global instance
extern EditorState g_EditorState;