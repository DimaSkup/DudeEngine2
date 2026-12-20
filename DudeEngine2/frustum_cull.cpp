/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     frustum_cull.cpp
    Desc:     cull all the invisible objects, and gather visible ones

    Created:  13.12.2026 by DimaSkup
\**********************************************************************************/
#include "frustum_cull.h"
#include "camera.h"
#include "r_main.h"
#include "entity_mgr.h"
#include "collision.h"
#include "components/transform.h"
#include "components/tile.h"
#include "components/collider.h"
#include "game_stat.h"
#include "timer.h"


// cached entities (are visible) for specific purpose
cvector<EntityID>    visEnemies;
cvector<EntityID>    visTriggers;

// colliders cached data
cvector<EntityID>    circleCollidersIds;
cvector<EntityID>    boxCollidersIds;
cvector<CircleFixed> circleColliders;
cvector<Recti>       boxColliders;

VisibleEntts g_VisibleEntts[NUM_LAYERS];


//---------------------------------------------------------
// private helpers
//---------------------------------------------------------
void GatherVisibleColliders();
void GatherVisibleTriggers();
void GatherVisibleEnemies();

//---------------------------------------------------------
// - cache all the currenly visible entities;
// - visible entities are slit by its layers
// - entity is visible if it is within camera's boundaries;
//---------------------------------------------------------
void FrustumCull()
{
    // clear visible entts from prev frame
    for (int i = 0; i < NUM_LAYERS; ++i)
        g_VisibleEntts[i].entts.clear();

    // build camera's rectangle for culling
    const Vec2i  camPos = GetCameraPos();
    const int     scale = g_Render.GetDrawScale();
    const Vec2i   camSz = Vec2iMul(GetCameraSize(), scale);
    const Recti camRect = { camPos.x, camPos.x+camSz.w, camPos.y, camPos.y+camSz.h };

    // go through each layer of entities and do frustum culling
    for (int i = 0; i < NUM_LAYERS; ++i)
    {
        const eLayerType layer = eLayerType(i);

        if (!g_EnttMgr.IsShowLayer(layer))
            continue;

        // tiles of the map we handle in a specific way
        if (layer == LAYER_TILEMAP)
        {
            for (Entity* pEntt : g_EnttMgr.GetEnttsByLayer(layer))
            {
                const Tile* t = pEntt->GetComponent<Tile>();
                if (CollisionRectiRecti(camRect, t->GetRectInWorld()))
                    g_VisibleEntts[i].entts.push_back(pEntt);
            }
        }

        // push UI elemenets without any test
        else if (layer == LAYER_UI)
        {
            g_VisibleEntts[i].entts = g_EnttMgr.GetEnttsByLayer(layer);
        }

        else
        {
            for (Entity* pEntt : g_EnttMgr.GetEnttsByLayer(layer))
            {
                const Recti r = pEntt->GetComponent<Transform>()->GetRectiW();
                if (CollisionRectiRecti(camRect, r))
                    g_VisibleEntts[i].entts.push_back(pEntt);
            }
        }
    }

    GatherVisibleColliders();
    GatherVisibleTriggers();
    GatherVisibleEnemies();
}

//---------------------------------------------------------
// gather all the currenly visible and SOLID (can't move through)
// entities with colliders
// (call it only after frustum culling for this frame since we use its results)
//---------------------------------------------------------
void GatherVisibleColliders()
{
    circleCollidersIds.clear();
    circleColliders.clear();
    boxCollidersIds.clear();
    boxColliders.clear();

    // gather entities with colliders
    for (const Entity* pEntt : g_VisibleEntts[LAYER_ENTITY].entts)
    {
        const Collider* c = pEntt->GetComponent<Collider>();

        if (!c)
            continue;

        if (!c->IsSolid())
            continue;


        // TODO: make this stuff to be branchless (make 2 types of arrays, for each eColliderType)
        switch (c->GetType())
        {
            case COLLIDER_BOX:
            {
                boxCollidersIds.push_back(pEntt->GetId());
                boxColliders.push_back(c->GetBoxInWorld());
                break; 
            }
            case COLLIDER_CIRCLE:
            {
                circleCollidersIds.push_back(pEntt->GetId());
                circleColliders.push_back(c->GetCircleInWorld());
                break;
            }
            default:
                LogErr(LOG, "unknown collider type (%d) for entt (%s)", (int)c->GetType(), pEntt->GetName());
        }
    }
}


//---------------------------------------------------------
// gather all the visible triggers
//---------------------------------------------------------
void GatherVisibleTriggers()
{
    const TimePoint beg = Sys_TimePoint();      // calc time duration

    visTriggers.clear();

    for (const Entity* pEntt : g_VisibleEntts[LAYER_ENTITY].entts)
    {
        if (pEntt->HasComponent(COMPONENT_TRIGGER))
            visTriggers.push_back(pEntt->GetId());
    }

    g_GameStat.updTimeMsTriggers = Sys_Milliseconds(beg, Sys_TimePoint());
}

//---------------------------------------------------------
// gather all the visible enemies
//---------------------------------------------------------
void GatherVisibleEnemies()
{
    visEnemies.clear();

    for (const Entity* pEntt : g_VisibleEntts[LAYER_ENTITY].entts)
    {
        if (pEntt->HasComponent(COMPONENT_ENEMY))
            visEnemies.push_back(pEntt->GetId());
    }
}

//---------------------------------------------------------
// return an array of currently visible colliders
//---------------------------------------------------------
const cvector<EntityID>& GetVisibleCircleCollidersIds()
{
    return circleCollidersIds;
}

const cvector<EntityID>& GetVisibleBoxCollidersIds()
{
    return boxCollidersIds;
}

const cvector<CircleFixed>& GetVisibleCircleColliders()
{
    return circleColliders;
}

const cvector<Recti>& GetVisibleBoxColliders()
{
    return boxColliders;
}

//---------------------------------------------------------
// return an array of currently visible enemies
//---------------------------------------------------------
const cvector<EntityID>& GetVisibleEnemies()
{
    return visEnemies;
}

//---------------------------------------------------------
// return an array of currently visible triggers
//---------------------------------------------------------
const cvector<EntityID>& GetVisibleTriggers()
{
    return visTriggers;
}