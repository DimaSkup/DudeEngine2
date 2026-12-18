/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     game_state_sandbox.cpp
    Desc:     replace the engine/game default flow (Init/Update/Render),
              with the sandbox flow

    Created:  01.12.2026 by DimaSkup
\**********************************************************************************/
#include "game_state_sandbox.h"
#include "r_main.h"
#include "input.h"
#include "math_helpers.h"
#include "log.h"
#include "entity_mgr.h"
#include "game_data.h"
#include "event_mgr.h"
#include <stdio.h>


//---------------------------------------------------------

struct Joint
{
    Vec2  pos;
    float length;	// fixed distance to its parent (if 0 then this joint is a root for IK)
};

struct Bone
{
    float angle;
    float length;
    Vec2 tipPos;
};

struct Bones
{
    Bone bones[2];
};

static const int NUM_JOINTS = 3;

float radiuses_[NUM_JOINTS];
Joint joints_[NUM_JOINTS];
Vec2 targetPos_;
Vec2 rootPos_;

Bones s_Bones;

//---------------------------------------------------------
// move the limb towards the target point
//---------------------------------------------------------
void FabrikForward()
{
    const size_t numJoints = NUM_JOINTS;
    joints_[numJoints - 1].pos = targetPos_;

    for (int i = numJoints - 2; i >= 0; --i)
    {
        Joint& prev = joints_[i + 1];
        Joint& curr = joints_[i];
        Vec2 dir = Vec2Sub(curr.pos, prev.pos);
        Vec2Normalize(dir);

        dir.x *= prev.length;
        dir.y *= prev.length;

        curr.pos.x = prev.pos.x + dir.x;
        curr.pos.y = prev.pos.y + dir.y;
    }
}

//---------------------------------------------------------
// move the limb towards the root point
//---------------------------------------------------------
void FabrikBackward()
{
    joints_[0].pos = rootPos_;

    for (int i = 0; i < NUM_JOINTS - 1; ++i)
    {
        Joint& curr = joints_[i];
        Joint& next = joints_[i + 1];

        Vec2 dir = Vec2Sub(next.pos, curr.pos);
        Vec2Normalize(dir);

        dir.x *= next.length;
        dir.y *= next.length;

        next.pos.x = curr.pos.x + dir.x;
        next.pos.y = curr.pos.y + dir.y;
    }
}

//---------------------------------------------------------
// 
//---------------------------------------------------------
bool CalcIK_2D_TwoBoneAnalytic(
    float& angle1, // out: angle of bone1
    float& angle2, // out: angle of bone2
    bool solvePosAngle2,    // solve for positive angle 2 instead of negative angle 2
    double length1,         // length of bone1. Must be >= 0
    double length2,         // length of bone2. Must be >= 0
    double targetX,         // target X position for the bones to reach
    double targetY)         // target Y position for the bones to reach
{
    assert(length1 >= 0);
    assert(length2 >= 0);

    const double epsilon = 0.0001;  // used to prevent division by small numbers

    bool bFoundValidSolution = true;

    double targetDistSqr = (SQR(targetX) + SQR(targetY));
    double targetDist = sqrt(targetDistSqr);

    //---------------------------------------------------
    // calc a new value for angle2 along with its cosine
    //---------------------------------------------------
    double sinAngle2 = 0;
    double cosAngle2 = 0;

    double cosAngle2Denom = 2 * length1 * length2;

    if (cosAngle2Denom > epsilon)
    {
        cosAngle2 = (targetDistSqr - SQR(length1) - SQR(length2)) / (cosAngle2Denom);

        // if out result is not in the legal cosine range, we can't find 
        // a legal solution for the target
        if ((cosAngle2 < -1.0) || (cosAngle2 > 1.0))
            bFoundValidSolution = false;

        // clamp our value into the range so we can calculate the best
        // solution when there are no valid ones
        cosAngle2 = Clamp(cosAngle2, -1.0, 1.0);

        // compute a new value for angle2
        angle2 = (float)acos(cosAngle2);


        // adjust for the desired bend direction
        if (!solvePosAngle2)
            angle2 = -angle2;

        // compute the sine of our angle
        sinAngle2 = sin(angle2);
    }

    else
    {
        // at least one of the bones has a zero length. This means our
        // solvable domain is a circle around the origin with a radius 
        // equal to the sum of our bone length
        double totalLenSqr = SQR(length1 + length2);

        if (targetDistSqr < (totalLenSqr - epsilon) ||
            targetDistSqr > (totalLenSqr + epsilon))
        {
            bFoundValidSolution = false;
        }

        // only the value of angle1 matters at this point.
        // we can just set angle2 to zero
        angle2 = 0.0;
        cosAngle2 = 1.0;
        sinAngle2 = 0.0;
    }

    //---------------------------------------------------
    // compute the value of angle1 based on the sine and cosine of angle2
    //---------------------------------------------------
    double triAdjacent = length1 + length2 * cosAngle2;
    double triOpposite = length2 * sinAngle2;

    double tanY = targetY*triAdjacent - targetX*triOpposite;
    double tanX = targetX*triAdjacent + targetY*triOpposite;

    angle1 = (float)atan2(tanY, tanX);

    return bFoundValidSolution;
}

//---------------------------------------------------------
// do some initialization stuff for this specific game state
//---------------------------------------------------------
void GameStateSandbox::Init()
{
    const Vec2 wndSz = ToVec2(g_Render.GetWndSize());
    float r = 200.0f;
    float len = r;
    float offsetY = 0;

    // setup the root
    Vec2 rootPos = { wndSz.w * 0.5f, wndSz.h };
    rootPos_ = rootPos;
    joints_[0].pos = rootPos;
    joints_[0].length = 0;

    // setup the rest of joints
    for (int i = 1; i < NUM_JOINTS; ++i)
    {
        joints_[i].pos = { rootPos.x, rootPos.y - offsetY };
        joints_[i].length = len;
        offsetY += len;
    }

    rootPos_ = { 1000, 500 };
    s_Bones.bones[0].length = 100.0f;
    s_Bones.bones[1].length = 100.0f;
}

//---------------------------------------------------------
// called once each time when we switch to this game state
//---------------------------------------------------------
void GameStateSandbox::OnEnter()
{
    LogDbg(LOG, "switch to sandbox mode");
    g_Render.SetFullscreen(true);
    g_Render.ShowSysCursor(true);
    g_EnttMgr.SetShowLayer(LAYER_UI, false);
    g_GameData.bGamePaused = true;
}

//---------------------------------------------------------
// called each frame to handle input from devices
//---------------------------------------------------------
void GameStateSandbox::ProcessInput()
{
    InputEvent e;

    while (InputGetEvent(&e))
    {
        // switch to the GameStateRun (continue game)
        if (e.type == EVENT_KEYDOWN)
        {
            if (e.keyboard.code == KEY_ESCAPE && !e.keyboard.bRepeat)
            {
                EventData data;
                data.ix = MODE_MENU;
                g_EventMgr.PostEvent("SWITCH_GAME_STATE", NO_DELAY, &data);
            }
        }
    }
}

//---------------------------------------------------------
// called each frame
//---------------------------------------------------------
void GameStateSandbox::Update(const float dt)
{
    const Mouse& m = GetMouseState();
    
    targetPos_ = ToVec2({ m.px, m.py });

    float dx = m.px - rootPos_.x;
    float dy = -(m.py - rootPos_.y);

    float angle = atan2f(dy, dx);
    float deg = RAD_TO_DEG(angle);

    printf("rad: %.2f    deg: %.2f          ", angle, deg);



    Vec2 target;
    target.x = +(targetPos_.x - rootPos_.x);
    target.y = -(targetPos_.y - rootPos_.y);

    //target.x = 0;
   // target.y = 100;

    printf("target: %.2f %.2f", target.x, target.y);

    Bone& b0 = s_Bones.bones[0];
    Bone& b1 = s_Bones.bones[1];

    bool res = CalcIK_2D_TwoBoneAnalytic(
        b0.angle,
        b1.angle,
        true,
        b0.length,
        b1.length,
        target.x,
        target.y);

    if (res)
    {
        SetConsoleColor(LOG_GREEN);
        printf("   HAS SOLUTION");
    }
    else
    {
        SetConsoleColor(LOG_RED);
        printf("   NO SOLUTION");
    }

    SetConsoleColor(LOG_RESET);


    printf("   a1(%.2f, %.2f)  a2(%.2f, %.2f)\n", b0.angle, RAD_TO_DEG(b0.angle), b1.angle, RAD_TO_DEG(b1.angle));

    b0.tipPos.x = rootPos_.x + (cosf(-b0.angle) * b0.length);
    b0.tipPos.y = rootPos_.y + (sinf(-b0.angle) * b0.length);

    b1.tipPos.x = b0.tipPos.x + (cosf(-b1.angle-b0.angle) * b1.length);
    b1.tipPos.y = b0.tipPos.y + (sinf(-b1.angle-b0.angle) * b1.length);


#if 0
    for (int i = 0; i < 3; ++i)
    {
        FabrikForward();
        FabrikBackward();
    }
#endif
}

//---------------------------------------------------------
// called once each time when we switch from this game state
//---------------------------------------------------------
void GameStateSandbox::OnExit()
{
}

//---------------------------------------------------------
// render stuff specific for this game state
//---------------------------------------------------------
void GameStateSandbox::Render()
{
    g_Render.SetDrawColor(COLOR_BLACK);

    // clear the back buffer
    g_Render.BeginFrame();


    //
    // draw a grid
    //
    g_Render.SetDrawColor(30, 30, 30, 255);

    // vertical lines
    for (int x = 0; x < 1920; x += 50)
        g_Render.DrawLine(x, 0, x, 1080);

    // horizontal lines
    for (int y = 0; y < 1080; y += 50)
        g_Render.DrawLine(0, y, 1920, y);


    Bone& b0 = s_Bones.bones[0];
    Bone& b1 = s_Bones.bones[1];

    // root
    g_Render.SetDrawColor(COLOR_WHITE);
    g_Render.DrawCircle((int)rootPos_.x, (int)rootPos_.y, 10);

    // other joints
    g_Render.SetDrawColor(COLOR_GREEN_DARK);
    g_Render.DrawCircle((int)b0.tipPos.x, (int)b0.tipPos.y, 10);
    g_Render.DrawCircle((int)b1.tipPos.x, (int)b1.tipPos.y, 10);

    g_Render.DrawLine((int)rootPos_.x, (int)rootPos_.y, (int)b0.tipPos.x, (int)b0.tipPos.y);
    g_Render.DrawLine((int)b0.tipPos.x, (int)b0.tipPos.y, (int)b1.tipPos.x, (int)b1.tipPos.y);


#if 0
    // draw joints (just circles)
    for (int i = 0; i < NUM_JOINTS; ++i)
    {
        const Joint& j = joints_[i];
        g_Render.DrawCircle(j.pos.x, j.pos.y, 10);
    }

    // draw lines btw joints
    for (int i = 0; i < NUM_JOINTS - 1; ++i)
    {
        const Joint& curr = joints_[i];
        const Joint& next = joints_[i + 1];

        g_Render.DrawLine(curr.pos.x, curr.pos.y, next.pos.x, next.pos.y);
    }
#endif


    // swap front and back buffers
    g_Render.RenderPresent();
}