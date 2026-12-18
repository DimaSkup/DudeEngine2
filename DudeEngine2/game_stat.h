/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:  game_stat.h
    Desc:      engine/game statistics about initialization, updating, rendering
    Created:   19.11.2026 by DimaSkup
\**********************************************************************************/
#ifndef GAME_STAT_H
#define GAME_STAT_H


// NOTE: where "Ms" - that means duration in milliseconds
struct GameStat
{
    float updTimeMs;            // the whole updating process (Game::Update())
    float updTimeMsComponents;  // updating of the entities components
    float updTimeMsFog;         // updating of the fog
    float updTimeMsGameUI;      // updating of the game's UI
    float updTimeMsLuaOnUpdate; // duration of execution Lua's function "OnUpdate"
    float updTimeMsTriggers;    // updating of triggers (gathering + triggering)
    float updTimeMsEvents;
    float updTimeMsFrustumCull; // duration of the frustum culling
    float updTimeMsPlayer;      // duration of the updating the player's states

    float updTimeMsEnemies;     // duration of the updating the enemies states
    float updTimeMsAIPathfinding;

};

// global instance
extern GameStat g_GameStat;


#endif
