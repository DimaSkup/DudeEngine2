/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename: tile.cpp

    Created:  15.12.2026 by DimaSkup
\**********************************************************************************/
#include "tile.h"
#include "../r_list.h"
#include "../camera.h"
#include <assert.h>


Tile::Tile(const Tile* t)
{
    assert(t);

    texId_   = t->texId_;
    srcRect_ = t->srcRect_;
    dstRect_ = t->dstRect_;
    color_   = t->color_;
    rect_    = rect_;
    pos_     = pos_;
    size_    = size_;
}

//-----------------------------------------------------

Tile::Tile(
    const int srcX,
    const int srcY,
    const int dstX,
    const int dstY,
    const int tileSz,   // size of a tile on the texture atlas
    const int cellSz,   // size of a target rectangle to draw a tile into
    const TexID texId)
{
    assert(srcX >= 0);
    assert(srcY >= 0);
    assert(dstX >= 0);
    assert(dstY >= 0);
    assert(tileSz > 0);
    assert(cellSz > 0);

    texId_ = texId;

    srcRect_.x0 = srcX;
    srcRect_.x1 = srcX + tileSz;
    srcRect_.y0 = srcY;
    srcRect_.y1 = srcY + tileSz;

    dstRect_.x0 = dstX;
    dstRect_.x1 = dstX + cellSz;
    dstRect_.y0 = dstY;
    dstRect_.y1 = dstY + cellSz;

    SetDstRect(dstRect_);

    SetColor(COLOR_WHITE);
}

//-----------------------------------------------------
// change position of the tile on screen according 
// to current position of the main camera
//-----------------------------------------------------
void Tile::Update(const float dt)
{
    const Vec2i camPos = GetCameraPos();

    dstRect_.x0 = pos_.x - camPos.x;
    dstRect_.x1 = dstRect_.x0 + size_.w;
    dstRect_.y0 = pos_.y - camPos.y;
    dstRect_.y1 = dstRect_.y0 + size_.h;
}

//-----------------------------------------------------
// push this tile for rendering into the render list
//-----------------------------------------------------
void Tile::Render()
{
    constexpr eRendererFlip flip = R_FLIP_NONE;
    constexpr int8 zIndex = 0;
    PushItemToRenderList(LAYER_TILEMAP, texId_, srcRect_, dstRect_, color_, flip, zIndex);
}


//-----------------------------------------------------
// setup where to render this tile, its position in world and size
//-----------------------------------------------------
void Tile::SetDstRect(const Recti& r)
{
    dstRect_ = r;
    rect_ = r;
    pos_ = { r.x0, r.y0 };
    size_ = { r.x1 - r.x0, r.y1 - r.y0 };
}

//-----------------------------------------------------
// setup a tint of this tile
//-----------------------------------------------------
void Tile::SetColor(uint8 r, uint g, uint b, uint a)
{
    color_.r = r;
    color_.g = g;
    color_.b = b;
    color_.a = a;
}
