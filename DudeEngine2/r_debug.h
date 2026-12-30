/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:   r_debug.h
    Desc:       all the stuff for debug rendering:
                visualize colliders, triggers, show runtime info, etc.
    Created:    DimaSkup
\**********************************************************************************/
#pragma once
#include "types.h"
#include "cvector.h"


// forward declaration (pointer use only)
class Entity;

class DbgRender
{
public:
    void Render(
        const cvector<Entity*> sceneObjects,
        const cvector<EntityID>& visibleTriggers,
        const cvector<EntityID>& visibleEnemies);

    void RenderEditorSelectedEnttsCursors(
        const EntityID* enttsIds,
        const int numEntts,
        const int pivotEnttIdx);

    void RenderDbgInfo();

private:
    void RenderScreenGrid();
    void RenderTriggers(const cvector<EntityID>& enttsIds);
    void RenderColliders(const cvector<Entity*>& entts);
    void RenderAttackRanges(const cvector<EntityID>& enemies);
    void RenderEnemiesVisibilityRanges(const cvector<EntityID>& enemies);
};
