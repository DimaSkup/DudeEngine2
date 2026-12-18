/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:   timer.h
    Desc:       wrapper over timers from different backends (SDL2, LDL, etc.)
    Created:    by DimaSkup
\**********************************************************************************/
#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>
#include <chrono>

//---------------------------------------------------------

using TimePoint = std::chrono::steady_clock::time_point;

//---------------------------------------------------------

void      Sys_TimerUpdate();
float     Sys_DeltaTime();
float     Sys_GameTime();

TimePoint Sys_TimePoint();
float     Sys_Milliseconds(const TimePoint& start, const TimePoint& end);

//---------------------------------------------------------

#ifdef __cplusplus
extern "C" {
#endif

void      Sys_Delay(uint32_t ms);
uint32_t  Sys_GetTicks();


#ifdef __cplusplus
}
#endif

#endif
