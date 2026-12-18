#include "collision.h"
#include "entity.h"
#include "components/transform.h"
#include "components/collider.h"
#include "frustum_cull.h"
#include "math_helpers.h"


//---------------------------------------------------------
// Desc:  update collision of input entity
// Args:  - vel:  velocity of this entity
//---------------------------------------------------------
void UpdateCollision(Entity* pEntt, const Vec2 vel, const float deltaTime)
{
    assert(pEntt);

    // if no velocity, then no reason to update 
    if (Vec2Dot(vel, vel) < EPSILON_E5)
        return;

    const EntityID enttId = pEntt->GetId();
    Transform*         t = pEntt->GetComponent<Transform>();
    const Collider* pCol = pEntt->GetComponent<Collider>();
    assert(t);
    assert(pCol);

    const eColliderType colType = pCol->GetType();

    // we do several steps (iterations) for collision tests
    const int steps = 3;
    const float deltaStride = deltaTime / steps;

    const cvector<EntityID>&    circleCollidersIds = GetVisibleCircleCollidersIds();
    const cvector<EntityID>&    boxCollidersIds    = GetVisibleBoxCollidersIds();
    const cvector<CircleFixed>& circleColliders    = GetVisibleCircleColliders();
    const cvector<Recti>&       boxColliders       = GetVisibleBoxColliders();


    if (colType == COLLIDER_CIRCLE)
    {
        const Vec2         offsetBase = Vec2Scale(vel, deltaStride);
        const CircleFixed circleLocal = pCol->GetCircle();

        // do several iterations for collision tests
        for (int it = 1; it <= steps; ++it)
        {
            Vec2           pos = t->GetPos();
            Vec2        offset = offsetBase;
            CircleFixed circle = circleLocal;

            // calc colliders in world space (separately horizontal and vertical offset)
            CircleFixed circleH = circle;
            CircleFixed circleV = circle;

            const Vec2i iPosOffset = ToVec2i(Vec2Add(pos, offset));

            // horizonal offset
            circleH.cx += iPosOffset.x;
            circleH.cy += (int)(pos.y);

            // vertical offset
            circleV.cx += (int)(pos.x);
            circleV.cy += iPosOffset.y;

            // full offset
            circle.cx += iPosOffset.x;
            circle.cy += iPosOffset.y;

            //
            // do collision tests against visible circular colliders
            //
            for (index i = 0; i < circleColliders.size(); ++i)
            {
                // prevent collision with itself
                if (circleCollidersIds[i] == enttId)
                    continue;

                if (!CollisionCircleCircle(circle, circleColliders[i]))
                    continue;

                // TODO: optimize
                const CircleFixed& target = circleColliders[i];
                const Vec2i        center = { circle.cx, circle.cy };
                const Vec2i  targetCenter = { target.cx, target.cy };
                const Vec2 targetToCircle = ToVec2(Vec2iSub(center, targetCenter));
                const float   distCenters = Vec2Length(targetToCircle);

                if (distCenters < EPSILON_E3)
                    continue;

                const float intersectDist = (float)(circle.r + target.r) - distCenters;
                const float invDist = 1.0f / distCenters;

                // adjust offset by distance of intersection 
                offset.x += (targetToCircle.x * invDist * intersectDist);
                offset.y += (targetToCircle.y * invDist * intersectDist);
            }

            //
            // do collision tests against visible rectangular colliders
            //
            for (index i = 0; i < boxColliders.size(); ++i)
            {
                if (CollisionBoxCircle(boxColliders[i], circleH))
                    offset.x = 0;

                if (CollisionBoxCircle(boxColliders[i], circleV))
                    offset.y = 0;
            }

            offset.x += (offset.x * 0.01f);
            offset.y += (offset.y * 0.01f);

            // offset the entity a bit
            t->Translate(offset);
        }
    }

    else if (colType == COLLIDER_BOX)
    {
        const Vec2 offsetBase = Vec2Scale(vel, deltaStride);
        const Recti  boxLocal = pCol->GetBox();

        // do several iterations for collision tests 
        for (int it = 1; it <= steps; ++it)
        {
            Vec2 offset = offsetBase;

            // calc colliders in world space (separately horizontal and vertical offset)
            Recti boxH = boxLocal;
            Recti boxV = boxLocal;

            const Vec2        fPos = t->GetPos();
            const Vec2i       iPos = ToVec2i(fPos);
            const Vec2i iPosOffset = ToVec2i(Vec2Add(fPos, offset));

            boxH.x0 += iPosOffset.x;
            boxH.x1 += iPosOffset.x;
            boxH.y0 += iPos.y;
            boxH.y1 += iPos.y;

            boxV.x0 += iPos.x;
            boxV.x1 += iPos.x;
            boxV.y0 += iPosOffset.y;
            boxV.y1 += iPosOffset.y;

            // do collision tests
            for (index i = 0; i < boxColliders.size(); ++i)
            {
                // prevent collision with itself
                if (boxCollidersIds[i] == enttId)
                    continue;

                if (CollisionRectiRecti(boxH, boxColliders[i]))
                    offset.x = 0;

                if (CollisionRectiRecti(boxV, boxColliders[i]))
                    offset.y = 0;
            }

            //
            // do collision tests against circular colliders
            //
            for (index i = 0; i < circleColliders.size(); ++i)
            {
                if (CollisionBoxCircle(boxH, circleColliders[i]))
                    offset.x = 0;

                if (CollisionBoxCircle(boxV, circleColliders[i]))
                    offset.y = 0;
            }

            // offset the entity a bit
            t->Translate(offset);
        }
    }

    else
    {
        LogFatal(LOG, "unknown type of collider (%d) for entt '%s'", colType, pEntt->GetName());
    }
}

//---------------------------------------------------------
// test collision: circle vs circle
//---------------------------------------------------------
bool CollisionCircleCircle(const CircleFixed& a, const CircleFixed& b)
{
    // if sqr dist between circles' centers are less that sqr sum of radiuses...
    //           sqr(r1 + r2) >= sqr_dist_btw_centers...
    return (SQR(a.r + b.r)) >= (SQR(a.cx - b.cx) + SQR(a.cy - b.cy));
}

//---------------------------------------------------------
// test collision: box vs circle
//---------------------------------------------------------
bool CollisionBoxCircle(const Recti& rect, const CircleFixed& c)
{
    // translate coordinates, placing C at origin
    const Vec2i min = { rect.x0-c.cx, rect.y0-c.cy };
    const Vec2i max = { rect.x1-c.cx, rect.y1-c.cy };

    // rect to left of circle center
    if (max.x < 0)   
    {
        if (max.y < 0)                                      // in upper left corner
            return (SQR(max.x) + SQR(max.y)) <= SQR(c.r);

        else if (min.y > 0)                                 // in lower left corner
            return (SQR(max.x) + SQR(min.y)) <= SQR(c.r);

        else                                                // rect due West of circle
            return abs(max.x) <= c.r;
    }
    // rect to right of circle center
    else if (min.x > 0)  
    {
        if (max.y < 0)                                      // in upper right corner
            return (SQR(min.x) + SQR(max.y)) <= SQR(c.r);

        else if (min.y > 0)                                 // in lower right corner
            return (SQR(min.x) + SQR(min.y)) <= SQR(c.r);

        else                                                // rect due East of circle
            return min.x < c.r;
    }
    // rect on circle vertical centerline
    else   
    {
        if (min.y > 0)                                      // rect due South of circle
            return min.y <= c.r;

        else if (max.y < 0)                                 // rect due North of circle
            return abs(max.y) <= c.r;

        else                                                // rect contains circle centerpoint
            return true;
    }
}