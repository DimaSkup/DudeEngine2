/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:   r_debug.cpp
    Desc:       all the stuff for debug rendering: 
                visualize colliders, triggers, show runtime info, etc.
    Created:    DimaSkup
\**********************************************************************************/
#include "r_debug.h"
#include "entity.h"
#include "color.h"
#include "vec2.h"
#include "r_main.h"
#include "game_data.h"
#include "camera.h"
#include "input.h"
#include "timer.h"
#include "game_stat.h"
#include "entity_mgr.h"
#include "asset_mgr.h"
#include "ui_text_mgr.h"
#include "components/transform.h"
#include "components/collider.h"
#include "components/player.h"
#include "components/enemy.h"


//---------------------------------------------------------
// render debugging stuff
//---------------------------------------------------------
void DbgRender::Render(
    const cvector<Entity*> sceneObjects, 
    const cvector<EntityID>& visibleTriggers,
    const cvector<EntityID>& visibleEnemies)
{
    // if we're in the game menu we render only dbg text
    if (g_GameData.bGamePaused)
    {
        if (g_GameData.bShowDebugInfo)
            RenderDbgInfo();
        return;
    }

    if (g_GameData.bShowColliders)
        RenderColliders(sceneObjects);

    if (g_GameData.bShowTriggers)
        RenderTriggers(visibleTriggers);

    if (g_GameData.bShowScreenDbgGrid)
        RenderScreenGrid();

    if (g_GameData.bShowAttackRange)
        RenderAttackRanges(visibleEnemies);

    if (g_GameData.bShowEnemyVisRange)
        RenderEnemiesVisibilityRanges(visibleEnemies);

    // text info
    if (g_GameData.bShowDebugInfo)
        RenderDbgInfo();
}

//---------------------------------------------------------
// render "cursors" to highlight selected entities in the editor;
// each cursor is just a rectangle around a selected entity
//---------------------------------------------------------
void DbgRender::RenderEditorSelectedEnttsCursors(
    const EntityID* enttsIds,
    const int numEntts,
    const int pivotEnttIdx)
{
    assert(enttsIds);
    assert(numEntts > 0);
    assert(pivotEnttIdx < numEntts);

    // correction of positioning
    const Vec2i offset = Vec2iNeg(GetCameraPos());

    // setup cursors params
    const Color orange = U32toRGBA(0xFF0080FF);    // orange
    const Color red    = U32toRGBA(0xFF0000FF);    // red
    const int borderWidth = 5;

    for (int i = 0; i < numEntts; ++i)
    {
        const Entity* pEntt = g_EnttMgr.GetEntt(enttsIds[i]);
        const Recti    rect = pEntt->GetComponent<Transform>()->GetRectiW();

        // endpoints (already screen coords)
        const int l = rect.x0 + offset.x;
        const int r = rect.x1 + offset.x;
        const int t = rect.y0 + offset.y;
        const int b = rect.y1 + offset.y;

        // pivot's cursor is orange
        if (pivotEnttIdx == i)
            g_Render.DrawRectEx(l, t, r, b, orange, borderWidth);
        else
            g_Render.DrawRectEx(l, t, r, b, red, borderWidth);
    }
}

//---------------------------------------------------------
// render debug info (text) onto the screen (when in game mode)
//---------------------------------------------------------
void DbgRender::RenderDbgInfo()
{
    static int fps = 0;
    static float timer = 0;

    const float dt = Sys_DeltaTime();

    timer += dt;

    // update fps each 0.1 sec
    if (timer > 0.1f)
    {
        timer = 0;
        fps = (int)floorf(1.0f / dt);
    }


    g_Text.SetFontType(FONT_TYPE_DEBUG);
    g_Text.SetTextColor(COLOR_WHITE);

    const int fontHeight = g_Text.GetFontHeight(FONT_TYPE_DEBUG);

    int px = 0;
    int py = 0;

    g_Text.SetPos(px, py);
    g_Text.Draw(L"Fps: %d", fps);
    py += fontHeight;

    g_Text.SetPos(px, py);
    g_Text.Draw(L"Frame time: %05.2f ms", dt * 1000.0f);
    py += fontHeight;
    
    g_Text.SetPos(px, py);
    g_Text.Draw(L"Mouse: %d:%d", GetMouseState().px, GetMouseState().py);
    py += fontHeight;

    //
    // UPDATE: timings
    //
    g_Text.SetPos(px, py);
    g_Text.Draw(L"Update:          %05.2f ms", g_GameStat.updTimeMs);
    py += fontHeight;

    g_Text.SetPos(px, py);
    g_Text.Draw(L"   components:   %05.2f ms", g_GameStat.updTimeMsComponents);
    py += fontHeight;

    g_Text.SetPos(px, py);
    g_Text.Draw(L"   fog:          %05.2f ms", g_GameStat.updTimeMsFog);
    py += fontHeight;

    g_Text.SetPos(px, py);
    g_Text.Draw(L"   game_ui:      %05.2f ms", g_GameStat.updTimeMsGameUI);
    py += fontHeight;

    g_Text.SetPos(px, py);
    g_Text.Draw(L"   LUA OnUpdate: %05.2f ms", g_GameStat.updTimeMsLuaOnUpdate);
    py += fontHeight;

    g_Text.SetPos(px, py);
    g_Text.Draw(L"   triggers:     %05.2f ms", g_GameStat.updTimeMsTriggers);
    py += fontHeight;

    g_Text.SetPos(px, py);
    g_Text.Draw(L"   events:       %05.2f ms", g_GameStat.updTimeMsEvents);
    py += fontHeight;

    g_Text.SetPos(px, py);
    g_Text.Draw(L"   frustum_cull: %05.2f ms", g_GameStat.updTimeMsFrustumCull);
    py += fontHeight;

    g_Text.SetPos(px, py);
    g_Text.Draw(L"   player:       %05.2f ms", g_GameStat.updTimeMsPlayer);
    py += fontHeight;

    g_Text.SetPos(px, py);
    g_Text.Draw(L"   enemies:      %05.2f ms", g_GameStat.updTimeMsEnemies);
    py += fontHeight;

    g_Text.SetPos(px, py);
    g_Text.Draw(L"      pathfinding:      %05.2f ms", g_GameStat.updTimeMsAIPathfinding);
    py += fontHeight;

    g_Text.SetFontType(FONT_TYPE_GAME);
}

//---------------------------------------------------------
// render a debug grid onto the screen
//---------------------------------------------------------
void DbgRender::RenderScreenGrid()
{
    const Vec2i wndSz = g_GameData.wndSize;
    const int quarterW = wndSz.w >> 2;
    const int quarterH = wndSz.h >> 2;

    g_Render.SetDrawColor(COLOR_GREEN);

    // vertical lines
    g_Render.DrawLine(quarterW * 1, 0, quarterW * 1, wndSz.h);  // left
    g_Render.DrawLine(quarterW * 2, 0, quarterW * 2, wndSz.h);  // center
    g_Render.DrawLine(quarterW * 3, 0, quarterW * 3, wndSz.h);  // right

    // horizontal
    g_Render.DrawLine(0, quarterH * 1, wndSz.w, quarterH * 1);  // top
    g_Render.DrawLine(0, quarterH * 2, wndSz.w, quarterH * 2);  // center
    g_Render.DrawLine(0, quarterH * 3, wndSz.w, quarterH * 3);  // bottom
}

//---------------------------------------------------------
// visualize attack ranges of the player and enemies
//---------------------------------------------------------
void DbgRender::RenderAttackRanges(const cvector<EntityID>& enemies)
{
    // subtract camera's position to convert point from world to screen space
    const Vec2i camPos = GetCameraPos();

    //
    // draw player's attack range
    //
    const Entity* pPlayerEntt = g_EnttMgr.GetPlayer();
    const Transform* t = pPlayerEntt->GetComponent<Transform>();
    const Player*    p = pPlayerEntt->GetComponent<Player>();
    assert(p);

    Vec2i          center = ToVec2i(t->GetCenter());
    const WeaponID  wpnId = p->GetCurrWeaponId();
    int            radius = g_AssetMgr.GetWpnById(wpnId)->attackRadius;

    g_Render.SetDrawColor(COLOR_RED);
    g_Render.DrawCircle(center.x-camPos.x, center.y-camPos.y, radius);


    //
    // visualize enemies' attack ranges
    //
    if (enemies.empty())
        return;

    for (const EntityID id : enemies)
    {
        const Entity* pEntt = g_EnttMgr.GetEntt(id);
        const Transform*  t = pEntt->GetComponent<Transform>();
        const Enemy*      e = pEntt->GetComponent<Enemy>();
        assert(e);

        center = ToVec2i(t->GetCenter());

        g_Render.DrawCircle(center.x-camPos.x, 
                            center.y-camPos.y, 
                            e->GetAttackRadius());
    }
}

//---------------------------------------------------------
// visualize range around each input enemy, where it can see the player
//---------------------------------------------------------
void DbgRender::RenderEnemiesVisibilityRanges(const cvector<EntityID>& enemies)
{
    if (enemies.empty())
        return;

    // subtract camera's position to convert from world to screen space
    const Vec2i camPos = GetCameraPos();
    
    g_Render.SetDrawColor(COLOR_YELLOW);

    for (const EntityID id : enemies)
    {
        const Entity* pEntt = g_EnttMgr.GetEntt(id);
        const Transform*  t = pEntt->GetComponent<Transform>();
        const Enemy*      e = pEntt->GetComponent<Enemy>();
        assert(e);

        const Vec2i c = ToVec2i(t->GetCenter());

        g_Render.DrawCircle(c.x-camPos.x, c.y-camPos.y, e->GetVisibilityRadius());
    }
}

//---------------------------------------------------------
// visualize triggers
//---------------------------------------------------------
void DbgRender::RenderTriggers(const cvector<EntityID>& enttsIds)
{
    // correction of positioning
    const Vec2i offset = Vec2iNeg(GetCameraPos());

    // apply the same rendering params for all the triggers
    g_Render.SetRenderDrawBlendMode(BLENDMODE_BLEND);
    g_Render.SetDrawColor(0, 0, 255, 128);

    // visualize each trigger
    for (const EntityID id : enttsIds)
    {
        const Entity* pEntt = g_EnttMgr.GetEntt(id);
        assert(pEntt->HasComponent(COMPONENT_TRIGGER));
        
        const Collider* c = pEntt->GetComponent<Collider>();
        assert(c);

        //
        // render a box
        //
        if (c->GetType() == COLLIDER_BOX)
        {
            const Recti box = c->GetBoxInWorld();

            // endpoints (already screen coords)
            const int l = box.x0 + offset.x;
            const int r = box.x1 + offset.x;
            const int t = box.y0 + offset.y;
            const int b = box.y1 + offset.y;

            g_Render.DrawFillRect(l, t, r, b);
        }

        //
        // render a circle
        //
        else if (c->GetType() == COLLIDER_CIRCLE)
        {
            const CircleFixed circle = c->GetCircleInWorld();
            const int cx = circle.cx + offset.x;
            const int cy = circle.cy + offset.y;

            g_Render.DrawCircle(cx, cy, circle.r);
        }
        else
        {
            LogErr(LOG, "unknown type of collider (entt [id: %d, name: %s], collider: %d", id, pEntt->GetName(), c->GetType());
        }

    }

    g_Render.SetRenderDrawBlendMode(BLENDMODE_NONE);
}

//---------------------------------------------------------
// visualize entities colliders' edges
//---------------------------------------------------------
void DbgRender::RenderColliders(const cvector<Entity*>& entts)
{
    // correction of positioning (from world space to screen space)
    const Vec2i offset = Vec2iNeg(GetCameraPos());

    g_Render.SetDrawColor(COLOR_YELLOW);

    for (Entity* pEntt : entts)
    {
        const Collider* c = pEntt->GetComponent<Collider>();
        if (!c)
            continue;

        //
        // render a box
        //
        if (c->GetType() == COLLIDER_BOX)
        {
            const Recti box = c->GetBoxInWorld();

            // endpoints (already screen coords)
            const int l = box.x0 + offset.x;
            const int r = box.x1 + offset.x;
            const int t = box.y0 + offset.y;
            const int b = box.y1 + offset.y;
            
            g_Render.DrawRect(l, t, r, b);
        }
        
        //
        // render a circle
        //
        else if (c->GetType() == COLLIDER_CIRCLE)
        {
            const CircleFixed circle = c->GetCircleInWorld();
            const int cx = circle.cx + offset.x;
            const int cy = circle.cy + offset.y;

            g_Render.DrawCircle(cx, cy, circle.r);
        }

        else
            LogErr(LOG, "unknown type of collider (%d) for entt", (int)c->GetType(), pEntt->GetName());
    }
}