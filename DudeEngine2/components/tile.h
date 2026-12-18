/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename: tile.h

    Created:  by DimaSkup
\**********************************************************************************/
#ifndef TILE_COMPONENT_H
#define TILE_COMPONENT_H

#include "../types.h"
#include "../vec2.h"
#include "../rect.h"
#include "../color.h"
#include "component.h"

class Tile : public Component
{
public:
    Tile(const Tile* t); 

    Tile(const int srcX,
         const int srcY,
         const int dstX,
         const int dstY,
         const int tileSz,   // size of a tile on the texture atlas
         const int cellSz,   // size of a target rectangle to draw a tile into
         const TexID texId);

    //-----------------------------------------------------

    virtual const char* GetComponentName() const override 
    { 
        return s_ComponentNames[COMPONENT_TILE];
    }

    virtual eComponentType GetComponentType() const override
    {
        return COMPONENT_TILE;
    }

    //-----------------------------------------------------

    virtual void Init() override {};
    virtual void Update(const float dt) override;
    virtual void Render() override;

    //-----------------------------------------------------

    void         SetSrcRect(const Recti& r)       { srcRect_ = r; }
    const Recti& GetSrcRect(void)           const { return srcRect_; }

    //-----------------------------------------------------

    void SetDstRect(const Recti& r);

    //-----------------------------------------------------
    
    const Recti& GetRectInWorld() const { return rect_; }
    
    //-----------------------------------------------------
    
    const Recti& GetDstRect() const { return dstRect_; }
    
    //-----------------------------------------------------

    void  SetTexture(TexID id)          { texId_ = id; }
    TexID GetTexture()            const { return texId_; }

    //-----------------------------------------------------

    Color GetColor()              const { return color_; }
    void  SetColor(const Color c)       { color_ = c; }

    void SetColor(uint8 r, uint g, uint b, uint a);

private:
    TexID texId_;
    Recti srcRect_;  // src rectangle on the texture atlas
    Recti dstRect_;  // where to render this tile
    Color color_;
    Recti rect_;        // TODO: do I need this variable?

    Vec2i pos_;      // position of this tile in world
    Vec2i size_;     // size in the world
};

#endif
