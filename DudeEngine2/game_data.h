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

    uint32   bRunning                : 1;           // once set to false then we will exit from the engine/game
    uint32   bShowFog                : 1;           // enable/disable fog rendering
    uint32   bNoClip                 : 1;           // if true: camera isn't stick to the player (free fly mode)
    uint32   bShowColliders          : 1;           // visualize colliders of entities
    uint32   bShowTriggers           : 1;           // visualize triggers
    uint32   bShowScreenDbgGrid      : 1;
    uint32   bShowAttackRange        : 1;           // visualize attack range of the player and enemies
    uint32   bDebugAINavigation      : 1;           // visualize AI navigation grid 
    uint32   bShowDebugInfo          : 1;
    uint32   bUseConsole             : 1;           // turn on/off the console
    uint32   bStickEnttToMouse       : 1;           // selected entities (actually pivot) are stick to the mouse cursor
    uint32   bPlayerInvisibleToEnemy : 1;
    uint32   bPlayerImmortal         : 1;
    uint32   bGamePaused             : 1;
    uint32   bReloadLevel            : 1;
    uint32   bShowEnemyVisRange      : 1;
};

// global instance
extern GameData g_GameData;

#endif
