/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     camera.h
    Desc:     camera data and functional

    Created:  14.12.2026 by DimaSkup
\**********************************************************************************/
#include "camera.h"
#include "input.h"
#include "game_data.h"
#include "math_helpers.h"
#include "noise.h"          // for Perlin Noise generation (used for camera shaking)
#include "timer.h"
#include <assert.h>
#include <stdlib.h>


struct Camera 
{
    Vec2i pos;            // camera top-left position in world
    Vec2i size;           // camera size in world
    Vec2i padding;        // padding of the camera's rectangle from world edges

    // camera's shaking params
    float shakeFactor;          // current intensity of shaking
    float angle;                // current angle of rotation
    float shakeInc;
    float shakeMaxAngle;
    float shakeMaxOffsetMag;    // magnitude of the maximal offset

    // camera's movement params
    float asymptoticAvgWeight;   // 0.01 = nice and slow (at 60 fps), 0.1 = reasonably fast, 0.5 = incredibly fast

    bool bEnableSmoothMove;
    bool bEnableShaking;
};

//---------------------------------------------------------

static Camera s_Camera =
{
    .pos                = {0,0},
    .size               = {800, 600},
    .padding            = {0,0},

    // camera's shaking params
    .shakeFactor        = 0.0f,
    .angle              = 0.0f,
    .shakeInc           = 0.0f,
    .shakeMaxAngle      = 0.0f,
    .shakeMaxOffsetMag  = 0.0f,

    // camera's movement params
    .asymptoticAvgWeight = 0.01f
};

//---------------------------------------------------------
// update main camera position
//---------------------------------------------------------
void UpdateCameraPos()
{
    const Mouse& mouse = GetMouseState();

    // free-fly mode (no clip)
    if (g_GameData.bNoClip)
    {
        static Vec2i camPos = s_Camera.pos;
        const MouseBtnState& mouseWheel = mouse.button[MOUSE_M];

        // move camera using pressing mouse wheel and moving mouse
        if (mouseWheel.bDown)
        {
            const Vec2i m = { mouse.px, mouse.py };
            const Vec2i w = { (int)mouseWheel.clickX, (int)mouseWheel.clickY };
            const Vec2i d = Vec2iSub(w, m);

            // update camera global pos
            s_Camera.pos = Vec2iAdd(camPos, d);
        }
        else
        {
            camPos = s_Camera.pos;
        }
    }

    // stick to the player
    else
    {
        // calc camera top-left pos in world (its center match with player's center)
        const Vec2i   wndSz = g_GameData.wndSize;
        const Vec2i  wndMid = { wndSz.w >> 1, wndSz.h >> 1 };
        Vec2i        camPos = { (int)g_GameData.playerCenter.x - wndMid.x,
                                (int)g_GameData.playerCenter.y - wndMid.y };

        // clamp camera pos (so it sticks to the world's edges)
        const Vec2i camMinPos = s_Camera.padding;
        const Vec2i camMaxPos = {
            g_GameData.iWorldSize.w - s_Camera.size.w - s_Camera.padding.w,
            g_GameData.iWorldSize.h - s_Camera.size.h - s_Camera.padding.h,
        };
        
        // clamp to world boundaries
        camPos = Vec2iClamp(camPos, camMinPos, camMaxPos);

        //
        // camera's center moves smoothly towards the player's center
        //
        if (s_Camera.bEnableSmoothMove)
        {
            // direction from old_pos => new_pos
            static Vec2 s_CamPos = ToVec2(s_Camera.pos);
            const Vec2 v = ToVec2(Vec2iSub(camPos, s_Camera.pos));

            s_CamPos.x += (v.x * s_Camera.asymptoticAvgWeight);
            s_CamPos.y += (v.y * s_Camera.asymptoticAvgWeight);

            s_Camera.pos = ToVec2i(s_CamPos);
        }
        else
        {
            s_Camera.pos = camPos;
        }

        //
        // shake the camera
        //
        if (s_Camera.bEnableShaking)
        {
            s_Camera.shakeFactor -= (s_Camera.shakeInc * Sys_DeltaTime());
            s_Camera.shakeFactor = clampf(s_Camera.shakeFactor, 0, 1);

            if (s_Camera.shakeFactor < EPSILON_E5)
                return;

            const float shake = s_Camera.shakeMaxOffsetMag * SQR(s_Camera.shakeFactor);

#if 0
            //
            // calc offset based on random values in range [0,1]
            //
            const float offsetX = shake * RandF(0, 1);
            const float offsetY = shake * RandF(0, 1);
#else
            //
            // calc offset based on Perlin Noise
            //
            const float gameTime = Sys_GameTime();
            const float x = gameTime * 200.0f;
            const float y = gameTime * 200.0f;

            Noise::PerlinConfig cfg;
            cfg.octaves = 16;
            cfg.scale = 5;
            cfg.seed = 0;
            const float offsetX = shake * Noise::PerlinFBM(x, y, cfg);

            cfg.seed++;
            const float offsetY = shake * Noise::PerlinFBM(x, y, cfg);
#endif

            //state.camAngle += angle;

            s_Camera.pos.x += (int)offsetX;
            s_Camera.pos.y += (int)offsetY;
        }
    }
}

//---------------------------------------------------------

void SetCameraPos(const int x, const int y) { s_Camera.pos = { x,y }; }
void SetCameraPos(const Vec2i& p)           { s_Camera.pos = p; }
void SetCameraPos(const Vec2& p)            { s_Camera.pos = ToVec2i(p); }

void SetCameraSize(const Vec2i& sz)
{
    assert(sz.w > 0 && sz.h > 0);
    s_Camera.size = sz;
}

void SetCameraPadding(const Vec2i& pad)
{
    assert(pad.x >= 0 && pad.y >= 0);
    s_Camera.padding = pad;
}

//---------------------------------------------------------

const Vec2i& GetCameraPos()      { return s_Camera.pos; }  
const Vec2i& GetCameraSize()     { return s_Camera.size; }  
const Vec2i& GetCameraPadding()  { return s_Camera.padding; }    

Recti GetCameraRect()     { return RectiInit(s_Camera.pos, s_Camera.size); }

//---------------------------------------------------------
// return a random position withing camera's boundaries
//---------------------------------------------------------
Vec2i GetRandPosWithinCamera()
{
    return { rand() % s_Camera.size.w + s_Camera.pos.x,
             rand() % s_Camera.size.h + s_Camera.pos.y };
}

//---------------------------------------------------------

void SetCameraShakeFactor(float factor)
{
    assert(factor >= 0);
    s_Camera.shakeFactor = factor;
}

void SetCameraShakeIncrement(float inc)
{
    assert(s_Camera.shakeInc >= 0.0f);
    s_Camera.shakeInc = inc;
}
//---------------------------------------------------------

void SetCameraShakeMaxOffsetMag(const float offsetMag)
{
    s_Camera.shakeMaxOffsetMag = offsetMag;
}

//---------------------------------------------------------

void SetCameraShakeMaxAngle(const float angle)
{
    s_Camera.shakeMaxAngle = angle;
}

//---------------------------------------------------------

void SetCameraAsymptoticAvgWeight(const float avgWeight)
{
    assert(avgWeight > 0.0f);
    s_Camera.asymptoticAvgWeight = avgWeight;
}

//---------------------------------------------------------

float GetCameraShakeIncrement()      { return s_Camera.shakeInc; }
float GetCameraShakeMaxOffsetMag()   { return s_Camera.shakeMaxOffsetMag; }
float GetCameraShakeMaxAngle()       { return s_Camera.angle; }
float GetCameraAsymptoticAvgWeight() { return s_Camera.asymptoticAvgWeight; }

//---------------------------------------------------------

bool IsCameraSmoothMove() { return s_Camera.bEnableSmoothMove; }
bool IsCameraShaking()    { return s_Camera.bEnableShaking; }

//---------------------------------------------------------

void EnableCameraSmoothMove(const bool state)
{
    s_Camera.bEnableSmoothMove = state;
}

void EnableCameraShaking(const bool state)
{
    s_Camera.bEnableShaking = state;
}