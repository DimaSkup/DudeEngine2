/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename: lua_lib_game.cpp
    Desc:     a library for using in Lua to work with game's common stuff
              (like game states, camera, etc.)
    Created:  08.08.2026 by DimaSkup
\**********************************************************************************/
#include "lua_lib_game.h"
#include "game_data.h"
#include "game.h"
#include "event_mgr.h"
#include "camera.h"
#include "timer.h"
#include <assert.h>



// the library name
static const char* s_LibName = "game";

inline Game* GetGame()
{
    assert(g_GameData.pGame != nullptr);
    return (Game*)g_GameData.pGame;
}

//---------------------------------------------------------
// return a name of the current game level
//---------------------------------------------------------
static int GetCurrLevelName(lua_State* L)
{
    assert(L);

    const char* levelName = GetGame()->GetCurrLevelName();
    assert(levelName && levelName[0] != '\0');

    lua_pushstring(L, levelName);
    return 1;   // number of results
}

//---------------------------------------------------------
// setup the camera's shake intensity (in range [0,1])
//---------------------------------------------------------
static int SetCameraShake(lua_State* L)
{
    assert(L);
    SetCameraShakeFactor((float)luaL_checknumber(L, 1));
    return 0;   // number of results
}

//---------------------------------------------------------
// get a random position within visible part of the scene/world
//---------------------------------------------------------
static int GetRandPosInVisWorld(lua_State* L)
{
    assert(L);

    const Vec2i p = GetRandPosWithinCamera();
    lua_pushinteger(L, p.x);
    lua_pushinteger(L, p.y);
    return 2;   // number of results
}

//---------------------------------------------------------
// at the beginning of the next frame we will load another game level by name
//---------------------------------------------------------
static int WantLoadLevel(lua_State* L)
{
    assert(L);
    const char* levelName = luaL_checkstring(L, 1);
    GetGame()->WantLoadLevel(levelName);
    return 0;   // number of results
}

//---------------------------------------------------------
// convert a world position into screen coords
//---------------------------------------------------------
static int WorldToScreen(lua_State* L)
{
    assert(L);
    const float px = (float)luaL_checknumber(L, 1);
    const float py = (float)luaL_checknumber(L, 2);
    const Vec2i p = GetGame()->WorldToScreen(Vec2(px, py));

    lua_pushinteger(L, p.x);
    lua_pushinteger(L, p.y);
    return 2;   // number of results
}

//---------------------------------------------------------
// return an identifier of entity related to game event
// (for instance: heal/damage this entity)
//---------------------------------------------------------
static int GetEventDataEnttId(lua_State* L)
{
    assert(L);
    const EventData* pData = g_EventMgr.GetEventData();
    assert(pData);
    lua_pushinteger(L, pData->receiverId);
    return 1;   // number of results
}

//---------------------------------------------------------
// some entity may trigger the event, so we want to know who it was
// (for instance: entity kill some another entity; who is killer?)
//---------------------------------------------------------
static int GetEventDataTriggeredBy(lua_State* L)
{
    assert(L);
    const EventData* pData = g_EventMgr.GetEventData();
    assert(pData);
    lua_pushinteger(L, pData->senderId);
    return 1;   // number of results
}

//---------------------------------------------------------
// return 1 integer from the data related to a game event (event which is currently handles)
//---------------------------------------------------------
static int GetEventDataInt(lua_State* L)
{
    assert(L);
    const EventData* pData = g_EventMgr.GetEventData();
    assert(pData);
    lua_pushinteger(L, pData->ix);
    return 1;   // number of results
}

//---------------------------------------------------------
// return 2 floats (vec2) related to game event (event which is currently handles)
// (for instance: entity is moving so we want to know its direction)
//---------------------------------------------------------
static int GetEventDataVec2(lua_State* L)
{
    assert(L);
    const EventData* pData = g_EventMgr.GetEventData();
    assert(pData);
    lua_pushnumber(L, pData->fx);
    lua_pushnumber(L, pData->fy);
    return 2;   // number of results
}

//---------------------------------------------------------

static int GetGameTime(lua_State* L)
{
    assert(L);
    lua_pushnumber(L, Sys_GameTime());
    return 1;   // number of results
}

//---------------------------------------------------------

static int GetDeltaTime(lua_State* L)
{
    assert(L);
    lua_pushnumber(L, Sys_DeltaTime());
    return 1;   // number of results
}

//---------------------------------------------------------

static int SwitchGameState(lua_State* L)
{
    const int state = (int)luaL_checkinteger(L, 1);
    GetGame()->SwitchGameState((eGameState)state);
    return 0;   // number of results
}

//---------------------------------------------------------

static int SaveGame(lua_State* L)
{
    GetGame()->SaveLevel();
    return 0;   // number of results;
}

//---------------------------------------------------------

static int QuitGame(lua_State* L)
{
    g_GameData.bRunning = false;    // on the next frame in the main game loop we will check this flag and shutdown the engine
    return 0;   // number of result
}

//---------------------------------------------------------
// the library functions
//---------------------------------------------------------
static const struct luaL_Reg s_LibFunx[] =
{
    {"GetCurrLevelName",        GetCurrLevelName},
                                
    {"SetCameraShake",          SetCameraShake},
    {"GetGameTime",             GetGameTime},
    {"GetDeltaTime",            GetDeltaTime},
    {"GetRandPosInVisWorld",    GetRandPosInVisWorld},
    {"WantLoadLevel",           WantLoadLevel},       
    {"WorldToScreen",           WorldToScreen},

    // get event related data
    {"GetEventDataEnttId",      GetEventDataEnttId},
    {"GetEventDataTriggeredBy", GetEventDataTriggeredBy},
    {"GetEventDataInt",         GetEventDataInt},
    {"GetEventDataVec2",        GetEventDataVec2},

    // switchers btw engine modes
    {"SwitchGameState",         SwitchGameState},

    {"SaveGame",                SaveGame},
    {"QuitGame",                QuitGame},

    {NULL, NULL}
};

//---------------------------------------------------------
// create the lib
//---------------------------------------------------------
static int LibRequire(lua_State* L)
{
    assert(L);
    luaL_newlib(L, s_LibFunx);
    return 1;   // number of results
}

//---------------------------------------------------------
// register the lib for the input Lua-state
//---------------------------------------------------------
void LuaLoadGameLib(lua_State* L)
{
    assert(L);
    luaL_requiref(L, s_LibName, LibRequire, 1);
    lua_pop(L, 1);  // pop the library from the stack
}