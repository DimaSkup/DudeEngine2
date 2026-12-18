#include "IK.h"
#include "entity_mgr.h"
#include "r_main.h"
#include "macros.h"
#include "game_state.h"
#include "math_helpers.h"
#include "input.h"
#include <time.h>

constexpr int NUM_SPIDER_LEGS = 8;
constexpr int NUM_SPIDER_SEGMENTS = 3;
constexpr int NUM_SPIDER_JOINTS = NUM_SPIDER_SEGMENTS + 1;
constexpr float SPEED_SPIDER_LEG = 500.0f;

struct SpiderLeg
{
    Joint joints[NUM_SPIDER_JOINTS];    // index 0 - root
    Vec2 rootPos;
    Vec2 tipPos;
    Vec2 targetPos;
    Vec2 tipPrevPos;
};

struct Spider
{
    Vec2 headCenter;
    float headRadius;
    Vec2 bodyCenter;
    Vec2 bodySize;
    Vec2 headRelPos;    // relative to body

    SpiderLeg legs[NUM_SPIDER_LEGS];
    float legLength;    // will be divided by NUM_SEGMENTS
};


struct LegsToUpdate
{
    SpiderLeg* legs[NUM_SPIDER_LEGS];
    int numLegs;                       // number of legs to update its step
};

//---------------------------------------------------------
// static data
//---------------------------------------------------------
static Spider spider;
static LegsToUpdate legsToUpdate;

//---------------------------------------------------------
//---------------------------------------------------------
void Limb::Init()
{
    memset(&spider, 0, sizeof(spider));


    spider.headRelPos = { 0, -50 };
    spider.headRadius = 20;
    spider.bodyCenter = { 500, 800 };
    spider.bodySize   = { 30, 40 };
    spider.headCenter = { spider.bodyCenter.x + spider.headRelPos.x,
                          spider.bodyCenter.y + spider.headRelPos.y };

    spider.legLength = 150.0f;

    float legSegmentLen = spider.legLength / NUM_SPIDER_SEGMENTS;
    float x, y;

    float baseAngle = 0;
    float knee2Angle = 0;
    float tipAngle = 0;

    srand(time(NULL));

    // init legs (each pair from top to bottom)
    for (int i = 0; i < NUM_SPIDER_LEGS; i+=2)
    {
        if (i == 0 || i == 1)
        {
            baseAngle = -PIDIV6;
            knee2Angle = -PIDIV2;
            tipAngle = -M_PI + PIDIV6;
            legSegmentLen = 50.0f;
        }
        else if (i == 2 || i == 3)
        {
            baseAngle = -PIDIV6 / 2;
            knee2Angle = -PIDIV2 + PIDIV6;
            tipAngle = -PIDIV2;
            legSegmentLen = 60.0f;
        }
        else if (i == 4 || i == 5)
        {
            baseAngle = 0;
            knee2Angle = PIDIV2 - PIDIV3;
            tipAngle = PIDIV2 - PIDIV6;
            legSegmentLen = 80.0f;
        }
        else if (i == 6 || i == 7)
        {
            baseAngle = PIDIV6;
            knee2Angle = PIDIV2 - PIDIV6;
            tipAngle = PIDIV2 + PIDIV6;
            legSegmentLen = 70.0f;
        }


        SpiderLeg& legR = spider.legs[i];

        // top right (root)
        x = cosf(baseAngle) * spider.headRadius;
        y = sinf(baseAngle) * spider.headRadius;
        legR.joints[0].pos = { x,y };
        legR.joints[0].length = 0;

        // top right (knee1)
        x = cosf(baseAngle) * (legSegmentLen + spider.headRadius);
        y = sinf(baseAngle) * (legSegmentLen + spider.headRadius);
        legR.joints[1].pos = { x,y };
        legR.joints[1].length = legSegmentLen;

        // top right (knee2)
        x = legR.joints[1].pos.x + cosf(knee2Angle) * legSegmentLen;
        y = legR.joints[1].pos.y + sinf(knee2Angle) * legSegmentLen;
        legR.joints[2].pos = { x,y };
        legR.joints[2].length = legSegmentLen;

        // top right (tip)
        x = legR.joints[2].pos.x + cosf(tipAngle) * legSegmentLen;
        y = legR.joints[2].pos.y + sinf(tipAngle) * legSegmentLen;
        legR.joints[3].pos = { x,y };
        legR.joints[3].length = legSegmentLen;


        //
        // left leg is reflected by Y-axis
        // 
        SpiderLeg& legL = spider.legs[i+1];

        // 
        // top left (root)
        legL.joints[0].pos = { -legR.joints[0].pos.x, legR.joints[0].pos.y };
        legL.joints[1].pos = { -legR.joints[1].pos.x, legR.joints[1].pos.y };
        legL.joints[2].pos = { -legR.joints[2].pos.x, legR.joints[2].pos.y };
        legL.joints[3].pos = { -legR.joints[3].pos.x, legR.joints[3].pos.y };

        legL.joints[0].length = 0;
        legL.joints[1].length = legSegmentLen;
        legL.joints[2].length = legSegmentLen;
        legL.joints[3].length = legSegmentLen;

        for (int i = 0; i < NUM_SPIDER_JOINTS; ++i)
        {
            legL.joints[i].pos.x += spider.headCenter.x;
            legL.joints[i].pos.y += spider.headCenter.y;

            legR.joints[i].pos.x += spider.headCenter.x;
            legR.joints[i].pos.y += spider.headCenter.y;
        }

        legR.rootPos   = legR.joints[0].pos;
        legR.targetPos = legR.joints[3].pos;
        legR.tipPos    = legR.joints[3].pos;

        legL.rootPos   = legL.joints[0].pos;
        legL.tipPos    = legL.joints[3].pos;
        legL.targetPos = legL.joints[3].pos;
    }
}

//---------------------------------------------------------

void DrawLegs()
{
    const Color colors[] = {
        COLOR_RED,
        COLOR_BLUE,
        COLOR_GREEN,
        COLOR_YELLOW,
    };

    for (int i = 0; i < NUM_SPIDER_LEGS; ++i)
    //for (int i = 0; i < NUM_SPIDER_LEGS; ++i)
    {
        g_Render.SetDrawColor(colors[i / 2]);

        const SpiderLeg& leg = spider.legs[i];

        // visualize joints
        for (int j = 1; j < NUM_SPIDER_JOINTS; ++j)
        {
            const Joint& joint = leg.joints[j];
            //g_Render.DrawCircle(joint.pos.x, joint.pos.y, 8);
        }

        // draw target pos
        g_Render.DrawCircleFill(leg.targetPos.x, leg.targetPos.y, 8);

        // draw tips' current pos
        g_Render.DrawCircle(leg.tipPos.x, leg.tipPos.y, 8);

        // draw lines between joints
        for (int j = 0; j < NUM_SPIDER_JOINTS-1; ++j)
        {
            const Joint& curr = leg.joints[j];
            const Joint& next = leg.joints[j+1];

            g_Render.DrawLine(curr.pos.x, curr.pos.y, 
                              next.pos.x, next.pos.y);
        }
    }
}

//---------------------------------------------------------
//---------------------------------------------------------
void Limb::Render()
{
    // set the background color 
    g_Render.SetDrawColor(0, 0, 0, 255);

    // clear the back buffer
    g_Render.BeginFrame();

    g_Render.SetDrawColor(COLOR_GREEN_DARK);

    g_Render.DrawCircle(spider.headCenter.x, spider.headCenter.y, spider.headRadius);
    
    g_Render.DrawElipse(spider.bodyCenter.x, spider.bodyCenter.y,
                        spider.bodySize.x, spider.bodySize.y);

    DrawLegs();

    // swap front and back buffers
    g_Render.RenderPresent();
}

//---------------------------------------------------------

void LegFabrikForward(SpiderLeg& leg)
{
    const size_t numJoints = NUM_SPIDER_JOINTS;
    //leg.joints[numJoints - 1].pos = leg.targetPos;
    leg.joints[numJoints - 1].pos = leg.tipPos;

    for (int i = numJoints - 2; i >= 0; --i)
    {
        Joint& prev = leg.joints[i + 1];
        Joint& curr = leg.joints[i];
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
void LegFabrikBackward(SpiderLeg& leg)
{
    leg.joints[0].pos = leg.rootPos;

    for (int i = 0; i < NUM_SPIDER_JOINTS - 1; ++i)
    {
        Joint& curr = leg.joints[i];
        Joint& next = leg.joints[i + 1];

        Vec2 dir = Vec2Sub(next.pos, curr.pos);
        Vec2Normalize(dir);

        dir.x *= next.length;
        dir.y *= next.length;

        next.pos.x = curr.pos.x + dir.x;
        next.pos.y = curr.pos.y + dir.y;
    }
}

//---------------------------------------------------------
// do F.A.B.R.I.K. for input spider's leg for several times
//---------------------------------------------------------
void ResolveLegIK(SpiderLeg& leg)
{
    for (int iter = 0; iter < 3; ++iter)
    {
        LegFabrikForward(leg);
        LegFabrikBackward(leg);
    }
}

//---------------------------------------------------------

void PushLegToStepUpdate(SpiderLeg& leg)
{
    int& numLegs = legsToUpdate.numLegs;

    // skip this leg if it is under update
    for (int i = 0; i < numLegs; ++i)
    {
        if (legsToUpdate.legs[i] == &leg)
            return;
    }

    if (numLegs < 8)
    {
        legsToUpdate.legs[numLegs] = &leg;
        leg.tipPrevPos = leg.joints[NUM_SPIDER_JOINTS - 1].pos;
        numLegs++;
    }
}

//---------------------------------------------------------
// update a step of a leg so it moves smoothly
//---------------------------------------------------------
void UpdateLegsSteps(const float dt)
{
    for (int i = 0; i < legsToUpdate.numLegs; ++i)
    {
        if (legsToUpdate.numLegs == 0)
            return;

        SpiderLeg& leg = *legsToUpdate.legs[i];

        if (Vec2SqrDist(&leg.tipPos, &leg.targetPos) < 100)
        {
            // swap & pop
            assert(legsToUpdate.numLegs > 0);
            legsToUpdate.legs[i] = legsToUpdate.legs[legsToUpdate.numLegs - 1];
            legsToUpdate.numLegs--;
            continue;
        }

        // smooth movement of the tip towards its target position
        Vec2 dir = Vec2Sub(leg.targetPos, leg.tipPrevPos);
        Vec2Normalize(dir);

        leg.tipPos.x += (dir.x * dt * SPEED_SPIDER_LEG);
        leg.tipPos.y += (dir.y * dt * SPEED_SPIDER_LEG);
        //leg.tipPos = leg.targetPos;
        
        ResolveLegIK(leg);

       
    }
}

//---------------------------------------------------------
// called each frame
//---------------------------------------------------------
void Limb::Update(const float dt)
{
    const Mouse& m = GetMouseState();

    float offY = m.py - spider.bodyCenter.y;

    spider.bodyCenter.y = m.py;
    spider.headCenter.y = spider.bodyCenter.y + spider.headRelPos.y;

    // update root pos of each leg
    for (int i = 0; i < NUM_SPIDER_LEGS; ++i)
    {
        SpiderLeg& leg = spider.legs[i];
        leg.joints[0].pos.y += offY;
        leg.rootPos = leg.joints[0].pos;
    }

    static int frameCounter = 0;
    printf("frame: %d,    numLegsToUpd: %d\n", frameCounter, legsToUpdate.numLegs);
    frameCounter++;

    UpdateLegsSteps(dt);

    // update target pos for each leg
    for (int i = 0; i < NUM_SPIDER_LEGS; ++i)
        spider.legs[i].targetPos.y += offY;

    // check if we need to move each particular leg
    for (int i = 0; i < NUM_SPIDER_LEGS; ++i)
    {
        SpiderLeg& leg = spider.legs[i];
        const float dist = Vec2Dist(&leg.targetPos, &leg.tipPos);

        if (dist > leg.joints[3].length)
        {
            PushLegToStepUpdate(leg);
        }
    }
}