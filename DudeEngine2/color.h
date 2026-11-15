/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename: color.h
    Desc:     different stuff to work with colors
    Created:  12.11.2026 by DimaSkup
\**********************************************************************************/
#pragma once
#include <inttypes.h>


struct Color
{
    union
    {
        uint32_t rgba;
        struct { uint8_t r, g, b, a; };
    };
};

//---------------------------------------------------------
// convert 4 uint8 values (rgba) into a single uint32 value (abgr)
//---------------------------------------------------------
#define RGBATOU32(r, g, b, a) \
    (((a) << 24) | ((b) << 16) | ((g) << 8) | (r))

//---------------------------------------------------------
// convert ABGR (uint32) into RGBA (4 uint8)
//---------------------------------------------------------
inline Color U32toRGBA(const uint32 c)
{
    Color color;

    color.r = (c & 0x000000FF);
    color.g = (c & 0x0000FF00) >> 8;
    color.b = (c & 0x00FF0000) >> 16;
    color.a = (c & 0xFF000000) >> 24;

    return color;
}
