/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:  game_data.h
    Desc:      data for the current frame of the game (mainly used for the game process)
    Created:   by DimaSkup
\**********************************************************************************/
#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "vec2.h"
#include "types.h"


//---------------------------------------------------------
// do we want to render some debug stuff?
//---------------------------------------------------------
enum eDbgRenderFlags
{
    R_DBG_TEXT_INFO         = 0,    // (hit F3) show text about fps, update/rendering stats, etc.
    R_DBG_TRIGGERS          = 1,    // visualize triggers
    R_DBG_SCREEN_GRID       = 2,    // show a grid over the screen (split it into equal parts, useful for UI alignment)
    R_DBG_ATTACK_RANGE      = 3,    // show attack range of the player and enemies
    R_DBG_AI_NAVIGATION     = 4,    // show AI navigation grid and enemies movement paths 
    R_DBG_VISIBILITY_RANGE  = 5,    // show visibility ranges of enemies, NPCs (for instance: if player got in such range - then enemy sees the player)
    R_DBG_COLLIDERS         = 6,    // visualize colliders of entities
};

//---------------------------------------------------------
// global data
//---------------------------------------------------------
struct GameData
{
    void* pRT;

    Vec2i    wndSize;           // current size of the game/editor window
    Vec2i    screenSize;        // size in pixels of your monitor (screen)
    Vec2i    viewportPos;       // top left viewport's corner position on the screen
    Vec2i    viewportSize;      // working area (rectangle where render the scene)

    Vec2i    mousePosW;         // mouse cursor position in the game world

    Vec2i    iWorldSize;
    Vec2     fWorldSize;
    Vec2i    iWorldPadding;
    Vec2     fWorldPadding;
    Vec2     playerPos;
    Vec2     playerCenter;

    void*    pGame;                                 // a ptr to the Game instance :)

    uint32   dbgFlags;
    uint16   bRunning                : 1;           // once set to false then we will exit from the engine/game
    uint16   bShowFog                : 1;           // enable/disable fog rendering
    uint16   bNoClip                 : 1;           // if true: camera isn't stick to the player (free fly mode)
    uint16   bUseConsole             : 1;           // turn on/off the console
    uint16   bStickEnttToMouse       : 1;           // selected entities (actually pivot) are stick to the mouse cursor
    uint16   bPlayerInvisibleToEnemy : 1;
    uint16   bPlayerImmortal         : 1;
    uint16   bGamePaused             : 1;
    uint16   bReloadLevel            : 1;
};

// global instance
extern GameData g_GameData;

#endif
