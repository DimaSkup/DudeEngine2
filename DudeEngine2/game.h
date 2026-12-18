/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:  game.h
    Desc:      this is the heart of this dude
    Created:   by DimaSkup
\**********************************************************************************/
#ifndef GAME_H
#define GAME_H
#include "types.h"

#include "vec2.h"
#include "rect.h"
#include "circle.h"
#include "noise.h"
#include "r_debug.h"
#include "quest_sys.h"
#include "game_state_mgr.h"


//---------------------------------------------------------
// forward declaration (pointer use only)
//---------------------------------------------------------
class Map;
class Entity;
class UI_Editor;
class UI_Game;
struct lua_State;
struct Texture;


//---------------------------------------------------------
// class name:  Game
//---------------------------------------------------------
class Game
{
public:
    struct GameInit
    {
        char startGameLevel[MAX_LEN_GAME_LVL_NAME];
        char langLocale[8];
        char dbgFontName[MAX_LEN_TEX_NAME];
        char dbgFontDataPath[64];
        char gameFontName[MAX_LEN_TEX_NAME];
        char gameFontDataPath[64];
    };

public:
    Game();
    ~Game();

    void          Init();
    void          ProcessInput();
    void          Update();
    void          Render();
    void          Shutdown();

    bool          IsRunning() const;
    bool          IsPaused() const;
                  
    void          SwitchGameState(const eGameState state);
                  
    const char*   GetLevelDirPath() const;
    const char*   GetCurrLevelName() const;
                  
    void          CreateLevel(const char* levelName);
    void          ReadGameInitParams(const char* filepath, GameInit& params);
    void          LoadLevel(const char* levelName, const GameInit& gameInit);
    void          WantLoadLevel(const char* levelName);
    bool          IsLevelExist(const char* levelName) const;
    void          SaveLevel();
    void          LoadMap(const char* mapPath);
                  
    uint          GetNumRenderItems(const eLayerType layer) const;
                  
    EntityID      GetPlayerId();
    Map*          GetMap();
    
    Vec2          ScreenToWorld(const Vec2i screenPos) const;
    Vec2i         WorldToScreen(const Vec2 p) const;
    Vec2i         WorldToScreen(const Vec2i p) const;

private:
    //
    // init / load / save / reload helpers
    //
    bool InitLua();
    void UpdateObstaclesInAIGrid();

    void ReloadLevel();          // reload the current level
    void ResetLevel();
    void CreatePrefabs();

    void RegEvents();
    void RegQuests();

    void LoadLevelSandbox(const GameInit& gameInit);
    void LoadLevelMetadata(const char* filepath, char(*)[128]);
    void SaveLevelMetadata(const char* filepath);

    //
    // update helpers
    //
    void UpdateWorldSize();

    

public:
    // all the quests
    cvector<Quest> quests_;

private:
    Map* pMap_;
    GameStateMgr gameStateMgr_;
    
    UI_Game*   pUiGame_;
    DbgRender  dbgRender_;

    
    char levelDirPath_[64];
    char levelName_[MAX_LEN_GAME_LVL_NAME];
    char levelToLoad_[MAX_LEN_GAME_LVL_NAME];

    bool bWantLoadLevel_;       // before the next frame we will load another level
};

//=============================================================================
// INLINE FUNCTIONS
//=============================================================================

inline Map* Game::GetMap()
{
    return pMap_;
}

inline const char* Game::GetCurrLevelName() const
{
    return levelName_;
}

inline const char* Game::GetLevelDirPath() const
{
    return levelDirPath_;
}

#endif

