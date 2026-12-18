/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename: timer.cpp
    Created:  by DimaSkup
\**********************************************************************************/
#include "timer.h"
#include "defines.h"

#if USE_SDL2
    #include "backends/SDL/sdl_timer.cpp"
#elif USE_LDL
    #include "backends/LDL/ldl_timer.cpp"
#else
    #error "No implementation selected"
#endif


//---------------------------------------------------------

const int FPS = 60;
const int FRAME_TARGET_TIME = 1000 / FPS;

static float s_DeltaTime = 0.0f;
static float s_GameTime = 0.0f;

static int s_TicksPrevFrame = 0.0f;

//---------------------------------------------------------

void Sys_TimerUpdate()
{
    const uint32_t ticks = Sys_GetTicks();

    // sleep the execution until we reach the target frame time in milliseconds
    int timeToWait = FRAME_TARGET_TIME - (ticks - s_TicksPrevFrame);

    // only call decaly if we are too fast to process this frame
    if (timeToWait > 0 && timeToWait <= FRAME_TARGET_TIME)
        Sys_Delay(timeToWait);

    // delta time
    float dt = (ticks - s_TicksPrevFrame) * 0.001f;

    // clamp delta time to a maximum value
    dt = (dt > 0.05f) ? 0.05f : dt;

    s_DeltaTime = dt;
    s_GameTime += dt;

    // set the new ticks for the current frame to be used in the next pass
    s_TicksPrevFrame = ticks;
}

//---------------------------------------------------------

float Sys_DeltaTime()
{
    return s_DeltaTime;
}

float Sys_GameTime()
{
    return s_GameTime;
}

//---------------------------------------------------------

TimePoint Sys_TimePoint()
{
    return std::chrono::steady_clock::now();
}

//---------------------------------------------------------
// get duration in milliseconds between two input time points
//---------------------------------------------------------
float Sys_Milliseconds(const TimePoint& start, const TimePoint& end)
{
    std::chrono::duration<float, std::milli> elapsed = end - start;
    return elapsed.count();
}