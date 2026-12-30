#include "fog.h"
#include "rect.h"
#include "entity_mgr.h"
#include "collision.h"
#include "r_main.h"
#include "texture.h"
#include "components/sprite.h"
#include "components/movement.h"
#include "camera.h"
#include "asset_mgr.h"


//---------------------------------------------------------
// global instance of the fog 
//---------------------------------------------------------
Fog g_Fog;

Recti    fogDstRects_[4];               // where to render each fog cell
EntityID playerId = INVALID_ENTT_ID;
EntityID fogId = INVALID_ENTT_ID;

//---------------------------------------------------------
// internal constants
//---------------------------------------------------------
#define NUM_FOG_RECTS 4         // number of fog rectangles around the player

//---------------------------------------------------------
// init some fog-related stuff
//---------------------------------------------------------
void Fog::Init(const EntityID inFogId)
{
    fogId    = inFogId;
    playerId = g_EnttMgr.GetEntt("player")->GetId();

    assert(fogId != INVALID_ENTT_ID);
    assert(playerId != INVALID_ENTT_ID);

    memset(fogDstRects_, 0, sizeof(fogDstRects_));
}

//---------------------------------------------------------
// return an ID of the "fog" entity
//---------------------------------------------------------
EntityID Fog::GetId() const
{
    assert(fogId != INVALID_ENTT_ID);
    return fogId;
}

//---------------------------------------------------------
// update fog translation and position around the camera's center;
// we will have 4 fog rectangles so we have to calculated its positions
//---------------------------------------------------------
void Fog::Update()
{
    // update a "camera rectangle" to be always around the player
    Entity* pFog = g_EnttMgr.GetEntt(fogId);
    Entity* pPlayer = g_EnttMgr.GetEntt(playerId);

    Transform* pFogTrans = pFog->GetComponent<Transform>();
    Transform* pPlayerTrans = pPlayer->GetComponent<Transform>();

    const Vec2i       camPos = GetCameraPos();
    const Recti      camRect = GetCameraRect();
    const Vec2    fPlayerPos = pPlayerTrans->GetCenter();

    // do hacky correction of the fog position if we just turned on the fog 
    if (!CollisionRectiRecti(pFogTrans->GetRectiW(), pPlayerTrans->GetRectiW()))
    {
        pFogTrans->SetPos(fPlayerPos);
    }

    const Vec2        fogPos = pFogTrans->GetPos();
    const Vec2         fogSz = ToVec2(pFogTrans->GetWorldSize());
    const Rect       fogRect = RectInit(fogPos, fogSz);

    Rect fogRects[NUM_FOG_RECTS] = { fogRect, fogRect, fogRect, fogRect };

    const bool bAppendRight = (camRect.x1 > fogRect.x1);
    const bool bAppendDown = (camRect.y1 > fogRect.y1);

    // horizontal rectangle append
    fogRects[1].x0 += (bAppendRight) ? fogSz.w : -fogSz.w;
    fogRects[1].x1 += (bAppendRight) ? fogSz.w : -fogSz.w;

    // vertical rectangle append
    fogRects[2].y0 += (bAppendDown) ? fogSz.h : -fogSz.h;
    fogRects[2].y1 += (bAppendDown) ? fogSz.h : -fogSz.h;

    // corner rectangle append
    fogRects[3] = RectInit({ fogRects[1].x0, fogRects[2].y0 }, fogSz);


    // calc fog base rectangle for the next frame
    for (int i = 0; i < NUM_FOG_RECTS; ++i)
    {
        if (CollisionRectPoint(fogRects[i], fPlayerPos))
        {
            const Vec2 pos = { fogRects[i].x0, fogRects[i].y0 };
            pFogTrans->SetPos(pos);
            i = NUM_FOG_RECTS;
        }
    }

    //
    // calc destination rectangles to render the fog into
    //

    // do calculations using integers to prevent gaps btw fog cells
    const Vec2i   iFogPos = ToVec2i({ floorf(fogPos.x), floorf(fogPos.y) });
    const Vec2i    iFogSz = pFogTrans->GetWorldSize();
    const Recti iBaseRect = RectiInit(iFogPos, iFogSz);

    Recti iDstRects[NUM_FOG_RECTS] = { iBaseRect, iBaseRect, iBaseRect, iBaseRect };

    // horizontal rectangle append
    iDstRects[1].x0 += (bAppendRight) ? iFogSz.w : -iFogSz.w;
    iDstRects[1].x1 += (bAppendRight) ? iFogSz.w : -iFogSz.w;

    // vertical rectangle append
    iDstRects[2].y0 += (bAppendDown) ? iFogSz.h : -iFogSz.h;
    iDstRects[2].y1 += (bAppendDown) ? iFogSz.h : -iFogSz.h;

    // corner rectangle append
    iDstRects[3] = RectiInit({ iDstRects[1].x0, iDstRects[2].y0 }, iFogSz);


    // calculate final position of fog on the screen
    for (int i = 0; i < NUM_FOG_RECTS; ++i)
    {
        fogDstRects_[i] = iDstRects[i];

        // adjust fog pos relatively to the camera
        fogDstRects_[i].x0 -= camPos.x;
        fogDstRects_[i].x1 -= camPos.x;
        fogDstRects_[i].y0 -= camPos.y;
        fogDstRects_[i].y1 -= camPos.y;
    }
}

//---------------------------------------------------------
// render a translucent fog planes over the main scene
//---------------------------------------------------------
void Fog::Render()
{
    if (fogId == INVALID_ENTT_ID)
        return;

    Sprite* pSpr = g_EnttMgr.GetEntt(fogId)->GetComponent<Sprite>();
    assert(pSpr);

    Texture* pTex = g_AssetMgr.GetTex(pSpr->GetTexId());
    const Recti  srcRect = pSpr->GetSrcRect();
    const Color  color = pSpr->GetColor();

    // enable translucency for the fog
    SetTextureBlendMode(pTex, BLENDMODE_BLEND);

    // render 4 fog rectangles around the player
    for (int i = 0; i < NUM_FOG_RECTS; ++i)
    {
        g_Render.DrawRectTex(pTex,
                             srcRect,
                             fogDstRects_[i],
                             color,
                             NO_FLIP,
                             NO_ROTATION_CENTER,
                             NO_ROTATION);
    }
}

//---------------------------------------------------------
// create a default fog (we will render it separately after the main scene)
//---------------------------------------------------------
void Fog::CreateDefault()
{
    const TexID texId = g_AssetMgr.LoadTexture("fog", "assets/images/common/fog_noise.png");
    assert(texId != INVALID_TEX_ID);

    const Vec2  pos = { 0, 0 };
    const Vec2  vel = { -30, 10 };
    const Vec2i size{ 2048, 2048 };
    const int   scale = 1;
    const bool  bFixedOnScreen = false;

    Entity* pFog = g_EnttMgr.AddEntt("fog", LAYER_ENTITY);
    assert(pFog->GetId() != INVALID_ENTT_ID);
    g_Fog.Init(pFog->GetId());

                  pFog->AddComponent<Movement>(vel.x, vel.y);
                  pFog->AddComponent<Transform>(pos, size, scale);
    Sprite& spr = pFog->AddComponent<Sprite>(texId, bFixedOnScreen);

    spr.SetColor(255, 255, 255, 100);
    spr.SetShow(true);
}