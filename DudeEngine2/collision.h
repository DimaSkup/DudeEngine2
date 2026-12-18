/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:  collision.h
    Desc:      2d collision tests
    Created:   22.05.2026 by DimaSkup
\**********************************************************************************/
#ifndef COLLISION_H
#define COLLISION_H

#include "rect.h"
#include "circle.h"
#include "macros.h"

// forward declaration (pointer use only)
class Entity;

// update collision for input entity
void UpdateCollision(Entity* pEntt, const Vec2 vel, const float deltaTime);

bool CollisionCircleCircle(const CircleFixed& a, const CircleFixed& b);
bool CollisionBoxCircle   (const Recti& rect, const CircleFixed& c);

// box vs point
inline bool CollisionRectPoint(const Recti& r, const Vec2i& p)
{
    return ((r.x0 <= p.x) && (p.x <= r.x1) && (r.y0 <= p.y) && (p.y <= r.y1));
}

// box vs point
inline bool CollisionRectPoint(const Rect& r, const Vec2& p)
{
    return ((r.x0 <= p.x) && (p.x <= r.x1) && (r.y0 <= p.y) && (p.y <= r.y1));
}

// box vs box
inline bool CollisionRectiRecti(const Recti& r1, const Recti& r2)
{
    return !(r1.x1 < r2.x0 || r2.x1 < r1.x0) &&
           !(r1.y1 < r2.y0 || r2.y1 < r1.y0);
}


#endif
