/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     frustum_cull.h
    Desc:     cull all the invisible objects, and gather visible ones

    Created:  13.12.2026 by DimaSkup
\**********************************************************************************/
#ifndef FRUSTUM_CULL_H
#define FRUSTUM_CULL_H

#include "types.h"
#include "cvector.h"
#include "circle.h"
#include "rect.h"

// forward declaration (pointer use only)
class Entity;

//---------------------------------------------------------
// a container for currently visible entities
//---------------------------------------------------------
struct VisibleEntts
{
    cvector<Entity*> entts;
};

// arrays of currently visible entities split by layers
extern VisibleEntts g_VisibleEntts[NUM_LAYERS];

//---------------------------------------------------------
// functions
//---------------------------------------------------------
void FrustumCull();
const cvector<EntityID>&    GetVisibleTriggers();
const cvector<EntityID>&    GetVisibleEnemies();

const cvector<EntityID>&    GetVisibleCircleCollidersIds();
const cvector<EntityID>&    GetVisibleBoxCollidersIds();

const cvector<CircleFixed>& GetVisibleCircleColliders();
const cvector<Recti>&       GetVisibleBoxColliders();

#endif

