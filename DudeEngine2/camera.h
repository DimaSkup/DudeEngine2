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
#ifndef CAMERA_H
#define CAMERA_H

#include "vec2.h"
#include "rect.h"

//---------------------------------------------------------

void UpdateCameraPos();

void SetCameraPos(const int x, const int y);
void SetCameraPos(const Vec2i& p);
void SetCameraPos(const Vec2& p);
void SetCameraSize(const Vec2i& sz);
void SetCameraPadding(const Vec2i& pad);

const Vec2i& GetCameraPos();
const Vec2i& GetCameraSize();
const Vec2i& GetCameraPadding();

Recti GetCameraRect();
Vec2i GetRandPosWithinCamera();


void SetCameraShakeFactor        (float factor);
void SetCameraShakeIncrement     (float inc);
void SetCameraShakeMaxOffsetMag  (const float offsetMag);
void SetCameraShakeMaxAngle      (const float angle);
void SetCameraAsymptoticAvgWeight(const float avgWeight);

float GetCameraShakeIncrement();
float GetCameraShakeMaxOffsetMag();
float GetCameraShakeMaxAngle();
float GetCameraAsymptoticAvgWeight();

bool IsCameraSmoothMove();
bool IsCameraShaking();

void EnableCameraSmoothMove      (const bool state);
void EnableCameraShaking         (const bool state);

#endif