/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename: game.cpp
    Created:  by DimaSkup
\**********************************************************************************/
#include "game.h"
#include "map.h"
#include "entity.h"
#include "log.h"
#include "consts.h"
#include "rect.h"
#include "collision.h"

#include "game_data.h"
#include "game_stat.h"
#include "math_helpers.h"
#include "mem_helpers.h"
#include "macros.h"
#include "input.h"
#include "prefab_creator.h"
#include "timer.h"
#include "file_sys.h"
#include "file.h"
#include "console.h"
#include "camera.h"
#include "fog.h"
#include "ai_path_finding.h"

#include "game_state_run.h"
#include "game_state_editor.h"
#include "game_state_sandbox.h"
#include "game_state_menu.h"

// render stuff
#include "r_main.h"
#include "r_list.h"     // render list

// UI stuff
#include "ui_game.h"
#include "ui_editor.h"
#include "ui_facade_engine.h"
#include "ui_editor_tilemap.h"
#include "ui_text_mgr.h"

// managers
#include "entity_mgr.h"
#include "asset_mgr.h"

// component (of Entity-Component)
#include "components/transform.h"
#include "components/sprite.h"
#include "components/keyboard.h"
#include "components/enemy.h"
#include "components/health.h"
#include "components/damage.h"
#include "components/tile.h"
#include "components/collider.h"
#include "components/player.h"
#include "components/movement.h"
#include "components/trigger.h"
#include "components/life_timer.h"
#include "components/hierarchy.h"

// LUA stuff
#include "lua_stuff.h"
#include "lua_lib_sys.h"
#include "lua_lib_game.h"
#include "lua_lib_input.h"
#include "lua_lib_entity.h"
#include "lua_lib_sound.h"
#include "lua_lib_enemy.h"
#include "lua_lib_player.h"
#include "lua_lib_text.h"


#include "game_data.h"
#include "frustum_cull.h"

#pragma warning (disable : 4996)

//---------------------------------------------------------
// global instances
//---------------------------------------------------------
GameData g_GameData;
GameStat g_GameStat;


//---------------------------------------------------------
// constructor / destructor
//---------------------------------------------------------
Game::Game() : pMap_(nullptr)
{
    STATIC_ASSERT(NUM_LAYERS == ARRAY_SIZE(s_LayerNames));

    g_pFacadeEngine = new UI_FacadeEngine(this);

    snprintf(levelName_,    sizeof(levelName_), defaultLevelName);
    snprintf(levelDirPath_, sizeof(levelDirPath_), "%s%s", PATH_LEVELS_DIR, levelName_);

    bWantLoadLevel_ = false;

    memset(levelToLoad_, 0, sizeof(levelToLoad_));
    memset(&g_GameStat, 0, sizeof(g_GameStat));
    memset(&g_GameData, 0, sizeof(g_GameData));

    g_GameData.bRunning = false;

    LogMsg(LOG, "game is created");
}

//---------------------------------------------------------

Game::~Game()
{
    
    CloseLogger();
}

//---------------------------------------------------------
// Desc:  initialize the game
//---------------------------------------------------------
void Game::Init()
{
    if (!g_Render.Init())
        LogFatal(LOG, "can't init the render");

    GameInit gameInit;
    ReadGameInitParams("init.cfg", gameInit);

    if (!InitLua())
        LogFatal(LOG, "can't init Lua");

    if (!g_Text.SetLocale(gameInit.langLocale))
        LogFatal(LOG, "can't load locale (%s)", gameInit.langLocale);

    // generate/load some default-invalid assets
    if (!g_AssetMgr.Init())
        LogFatal(LOG, "can't init the ASSETS mgr");

    InputInit();


    // setup game global state
    g_GameData.pGame = this;
    g_GameData.bRunning = true;
    g_GameData.bDebugAINavigation = false;

    RegEvents();
    RegQuests();

    LoadLevel(gameInit.startGameLevel, gameInit);

    //
    // create and register all the game states
    //
    IGameState* pState = nullptr;

    pState = NEW GameStateRun();
    assert(pState);
    gameStateMgr_.RegState(MODE_GAME, pState);
    pState->Init();

    pState = NEW GameStateEditor();
    assert(pState);
    gameStateMgr_.RegState(MODE_EDITOR, pState);
    pState->Init();

    pState = NEW GameStateSandbox();
    assert(pState);
    gameStateMgr_.RegState(MODE_SANDBOX, pState);
    pState->Init();

    pState = NEW GameStateMenu();
    assert(pState);
    gameStateMgr_.RegState(MODE_MENU, pState);
    pState->Init();

    // we start in the game menu
    SwitchGameState(MODE_MENU);

    g_UiGame.Init();
}

//---------------------------------------------------------
// reload the current level
//---------------------------------------------------------
void Game::ReloadLevel()
{
    Game::GameInit gameInit;
    ReadGameInitParams("init.cfg", gameInit);
    LoadLevel(levelName_, gameInit);
}

//---------------------------------------------------------
// register game events here and bind handlers for them
//---------------------------------------------------------
void Game::RegEvents()
{
    g_EventMgr.Subscribe("entt_keyboard_move",    "EventHandlerKeyboard");
    g_EventMgr.Subscribe("entt_nomove",           "EventHandlerEnttNoMove");
    g_EventMgr.Subscribe("DAMAGE_ENTT",           "EventHandlerDamageEntt");
    g_EventMgr.Subscribe("teleport_dungeon",      "EventLoadLevelDungeon");
    g_EventMgr.Subscribe("teleport_meadows",      "EventLoadLevelMeadows");
    g_EventMgr.Subscribe("teleport_graveyard",    "EventLoadLevelGraveyard");
    g_EventMgr.Subscribe("ENTITY_DIED",           "EventHandlerEnttDied");
    g_EventMgr.Subscribe("NEAR_DEAD_ENEMY",       "EventHandlerNearDeadEnemy");

    g_EventMgr.Subscribe("SAVE_GAME",             "SaveGame");
                                                  
    g_EventMgr.Subscribe("ON_ENTER_TEST",         "LuaTestOnEnter");
    g_EventMgr.Subscribe("ON_COLLIDE_TEST",       "LuaHealZone");
    g_EventMgr.Subscribe("ON_LEAVE_TEST",         "LuaTestOnLeave");
                                                  
    g_EventMgr.Subscribe("SWITCH_GAME_STATE",     "SwitchGameState");

    g_EventMgr.Subscribe("GOTO_CREATE_NEW_GAME",    "GotoCreateNewGame");
    g_EventMgr.Subscribe("GOTO_SAVE_GAME",          "GotoSaveGame");
    g_EventMgr.Subscribe("GOTO_LOAD_GAME",          "GotoLoadGame");
    g_EventMgr.Subscribe("GOTO_OPTIONS",            "GotoOptions");

    g_EventMgr.Subscribe("MENU_BTN_HOVERED",        "MenuBtnHovered");
    g_EventMgr.Subscribe("MENU_BTN_RELEASED",       "MenuBtnReleased");

    g_EventMgr.Subscribe("QUIT_GAME",               "QuitGame");
}

//---------------------------------------------------------
//---------------------------------------------------------
void Game::RegQuests()
{
    // manually add some quests
    quests_.push_back(Quest());
    Quest& quest = quests_.back();

    InitQuestKillBats(&quest);
}

//---------------------------------------------------------
// Desc:  handle all the input from the player's devices
//---------------------------------------------------------
void Game::ProcessInput()
{
    InputProcess();
    gameStateMgr_.GetCurrState()->ProcessInput();
}

//---------------------------------------------------------
// if false then we shutdown the game
//---------------------------------------------------------
bool Game::IsRunning() const
{
    return g_GameData.bRunning;
}

//---------------------------------------------------------
// is game paused?
//---------------------------------------------------------
bool Game::IsPaused() const
{
    return g_GameData.bGamePaused;
}

//---------------------------------------------------------
// switch the engine/game to another state (for instance: from game to menu)
//---------------------------------------------------------
void Game::SwitchGameState(const eGameState state)
{
    gameStateMgr_.SwitchState(state);
}

//---------------------------------------------------------
// convert screen position into world position
//---------------------------------------------------------
Vec2 Game::ScreenToWorld(const Vec2i s) const
{
    const Vec2i camPos = GetCameraPos();
    const float x = s.x + camPos.x - (float)g_GameData.viewportPos.x;
    const float y = s.y + camPos.y - (float)g_GameData.viewportPos.y;
    return Vec2 { x,y };
}

//---------------------------------------------------------
// convert world position into screen coords
//---------------------------------------------------------
Vec2i Game::WorldToScreen(const Vec2 p) const 
{
    const Vec2i camPos = GetCameraPos();
    const float x = p.x + g_GameData.viewportPos.x - camPos.x;
    const float y = p.y + g_GameData.viewportPos.y - camPos.y;
    return Vec2i((int)x, (int)y);
}

Vec2i Game::WorldToScreen(const Vec2i p) const 
{
    return WorldToScreen(ToVec2(p));
}



//---------------------------------------------------------
// Desc:  updating all the parts of the game
//---------------------------------------------------------
void Game::Update()
{
    if (bWantLoadLevel_)
    {
        GameInit gameInit;
        ReadGameInitParams("init.cfg", gameInit);
        LoadLevel(levelToLoad_, gameInit);
    }

    if (g_GameData.bReloadLevel)
    {
        ReloadLevel();
        g_GameData.bReloadLevel = false;
    }

    Sys_TimerUpdate();

    // when calculate updating duration, we don't condider possible delaying before
    const TimePoint updTimeStart = Sys_TimePoint();
    TimePoint beg;
    memset(&g_GameStat, 0, sizeof(g_GameStat));


    // 
    // frustum culling: gather all the visible objects, colliders, enemies, etc.
    //
    beg = Sys_TimePoint();
    FrustumCull();
    g_GameStat.updTimeMsFrustumCull = Sys_Milliseconds(beg, Sys_TimePoint());

    float dt = Sys_DeltaTime();
    gameStateMgr_.GetCurrState()->Update(dt);

    g_UiGame.Update(dt);

    //if (IsPaused())
    //    dt = 0.0f;

    g_AIPathFinding.Update();


    //
    // update entities' components
    //
    beg = Sys_TimePoint();
    g_EnttMgr.Update(dt);
    g_GameStat.updTimeMsComponents = Sys_Milliseconds(beg, Sys_TimePoint());

    UpdateCameraPos();

    


    //
    // trigger events
    //
    beg = Sys_TimePoint();

    // handle events from the events queue
    while (const Event* pEvent = g_EventMgr.GetNextEvent())
    {
        //assert(pEvent->id != INVALID_EVENT_ID);
        g_EventMgr.TriggerEvent(pEvent->id, &pEvent->data);
    }

    const float currTime = Sys_GameTime();

    for (Event& e : g_EventMgr.GetDelayedEvents())
    {
        if (e.dispatchTime < currTime)
        {
            //assert(e.id != INVALID_EVENT_ID);
            g_EventMgr.TriggerEvent(e.id, &e.data);
        }
    }

    g_GameStat.updTimeMsEvents = Sys_Milliseconds(beg, Sys_TimePoint());

   
    g_Text.Update(dt);

    g_GameStat.updTimeMs = Sys_Milliseconds(updTimeStart, Sys_TimePoint());

}

//---------------------------------------------------------
// Desc:  render stuff onto the screen
//---------------------------------------------------------
void Game::Render()
{
    // set the background color and clear back buffer
    g_Render.SetDrawColor(COLOR_BLACK);
    g_Render.BeginFrame();

    gameStateMgr_.GetCurrState()->Render();

    // swap front and back buffers
    g_Render.RenderPresent();
}

//---------------------------------------------------------
// Desc:  release the game resources, entities, render, etc.
//---------------------------------------------------------
void Game::Shutdown()
{
    lua_close(g_pLuaState);
    SafeDelete(pMap_);
    g_AssetMgr.ClearData();
    g_EnttMgr.ClearData();
    LogMsg(LOG, "game is shutted down");
}

//---------------------------------------------------------
// create a new empty level
//---------------------------------------------------------
void Game::CreateLevel(const char* levelName)
{
    assert(levelName && levelName[0] != '\0');

    // create a directory for this level
    snprintf(levelDirPath_, sizeof(levelDirPath_), "%s%s/", PATH_LEVELS_DIR, levelName);
    if (!FileSys::CreateDir(levelDirPath_))
    {
        LogErr(LOG, "can't create new a dir for level: %s", levelName);
        return;
    }

    // setup a name of the level
    snprintf(levelName_, sizeof(levelName_), "%s", levelName);

    GameInit gameInit;
    ReadGameInitParams("init.cfg", gameInit);

    ResetLevel();                   // release all the previous resources...
    LoadLevelSandbox(gameInit);     // load empty level...
    SaveLevel();                    // save it to create related files
    CreatePrefabs();
    WantLoadLevel(levelName_);      // and at last switch to this level...
}

//---------------------------------------------------------
// set that before the next update we load another level by name
//---------------------------------------------------------
void Game::WantLoadLevel(const char* levelName)
{
    assert(levelName && levelName[0] != '\0');

    if (!IsLevelExist(levelName))
        return;

    snprintf(levelToLoad_, sizeof(levelToLoad_), "%s", levelName);
    bWantLoadLevel_ = true;
}

//---------------------------------------------------------
// check if we have such a game level by input name
//---------------------------------------------------------
bool Game::IsLevelExist(const char* levelName) const
{
    assert(levelName && levelName[0] != '\0');

    char pathToLevelFile[128];
    snprintf(pathToLevelFile, sizeof(pathToLevelFile), "%s%s", PATH_LEVELS_DIR, levelName);

    if (FileSys::IsDirExist(pathToLevelFile))
        return true;
    
    LogErr(LOG, "DUDE, there is no level by name: %s", levelName);
    return false;
}

//---------------------------------------------------------
// read game initialization parameters from a file;
// and setup some global states of the game
//---------------------------------------------------------
void Game::ReadGameInitParams(const char* filepath, GameInit& params)
{
    assert(filepath && filepath[0] != '\0');
    
    memset(&params, 0, sizeof(params));

    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    int count = 0;
    char buf[128];
    char key[32];
    char value[64];

    while (fgets(buf, sizeof(buf), fp))
    {
        count = sscanf(buf, "%s %s ", key, value);
        if (count != 2)
            LogFatal(LOG, "can't parse a str '%s' from file: %s", buf, filepath);


        if (strcmp(key, "start_level") == 0)
            strcpy(params.startGameLevel, value);

        else if (strcmp(key, "lang_locale") == 0)
            strcpy(params.langLocale, value);

        else if (strcmp(key, "dbg_font") == 0)
            strcpy(params.dbgFontName, value);

        else if (strcmp(key, "dbg_font_data") == 0)
            strcpy(params.dbgFontDataPath, value);

        else if (strcmp(key, "game_font") == 0)
            strcpy(params.gameFontName, value);

        else if (strcmp(key, "game_font_data") == 0)
            strcpy(params.gameFontDataPath, value);

        else if (strcmp(key, "cam_shake_inc") == 0)
            SetCameraShakeIncrement((float)atof(value));

        else if (strcmp(key, "cam_shake_max_angle") == 0)
            SetCameraShakeMaxAngle((float)atof(value));

        else if (strcmp(key, "cam_shake_max_offset") == 0)
            SetCameraShakeMaxOffsetMag((float)atof(value));

        else if (strcmp(key, "cam_asymptotic_avg_weight") == 0)
            SetCameraAsymptoticAvgWeight((float)atof(value));

        else if (strcmp(key, "b_cam_smooth_move") == 0)
            EnableCameraSmoothMove((bool)atoi(value));

        else if (strcmp(key, "b_cam_shaking") == 0)
            EnableCameraShaking((bool)atoi(value));

        else if (strcmp(key, "world_pad_x") == 0)
            g_GameData.iWorldPadding.x = atoi(value);

        else if (strcmp(key, "world_pad_y") == 0)
            g_GameData.iWorldPadding.y = atoi(value);

        else
            LogFatal(LOG, "unknown key '%s' from the init file: %s", key, filepath);
    }


    SetCameraSize(g_Render.GetWndSize());
    g_GameData.wndSize       = g_Render.GetWndSize();
    g_GameData.screenSize    = g_Render.GetFullscreenSize();
    g_GameData.fWorldPadding = ToVec2(g_GameData.iWorldPadding);
    
    assert(g_GameData.iWorldPadding.x >= 0);
    assert(g_GameData.iWorldPadding.y >= 0);

    fclose(fp);
}

//---------------------------------------------------------
// Desc:  load a level by name
//---------------------------------------------------------
void Game::LoadLevel(const char* levelName, const GameInit& gameInit)
{
    assert(levelName && levelName[0] != '\0');
    LogMsg(LOG, "start loading of a level: %s", levelName);

    ResetLevel();
    

    snprintf(levelName_,      sizeof(levelName_),      levelName);
    snprintf(levelDirPath_,   sizeof(levelDirPath_),   "%s%s/",          PATH_LEVELS_DIR, levelName);

    //
    // load level's data and assets
    //
    char filepath[128];
    char mapFilepath[128];

    // load common data for the level
    snprintf(filepath, sizeof(filepath), "%s/level.lvl", levelDirPath_);
    LoadLevelMetadata(filepath, &mapFilepath);

    // load entities
    snprintf(filepath, sizeof(filepath), "%s/entts.entt", levelDirPath_);
    g_EnttMgr.LoadEntts(filepath);
    g_EnttMgr.LoadEntts("assets/common/ui.entt");

    // load sounds
    snprintf(filepath, sizeof(filepath), "%s/sounds.cfg", levelDirPath_);
    g_AssetMgr.LoadSounds(filepath, AssetMgr::ASSET_ATTR_NONE);

    // load another map
    LoadMap(mapFilepath);

    g_GameData.bShowFog = true;

    // we don't want to load some level on the next frame
    bWantLoadLevel_ = false;
    memset(levelToLoad_, 0, sizeof(levelToLoad_));

    //
    // load fonts
    //
    TexID dbgFontTexId  = g_AssetMgr.GetTexId(gameInit.dbgFontName);
    TexID gameFontTexId = g_AssetMgr.GetTexId(gameInit.gameFontName);
    
    g_Text.InitFont(FONT_TYPE_DEBUG, dbgFontTexId,  gameInit.dbgFontDataPath);
    g_Text.InitFont(FONT_TYPE_GAME,  gameFontTexId, gameInit.gameFontDataPath);
    g_Text.SetFontType(FONT_TYPE_GAME);

   
    // hacky update of the animations
    g_EnttMgr.Update(1.0f);

    // create prefabs which are used for instantiation of entities (in the editor)
    CreatePrefabs();

    // do some additional setup using scripts
    LuaCall("OnInit");

    g_AIPathFinding.Init(g_GameData.iWorldSize.x, g_GameData.iWorldSize.y);
    UpdateObstaclesInAIGrid();

    LogMsg(LOG, "level is loaded: %s", levelName_);
}

//---------------------------------------------------------
// save current level
//---------------------------------------------------------
void Game::SaveLevel()
{
    // don't save a sandbox level
    if (strcmp(levelName_, "sandbox") == 0)
        return;

    char filepath[128];

    g_AssetMgr.SaveCommonAssets();

    // save data related to this level
    snprintf(filepath, sizeof(filepath), "%s%s", levelDirPath_, "level.lvl");
    SaveLevelMetadata(filepath);

    snprintf(filepath, sizeof(filepath), "%s%s", levelDirPath_, "entts.entt");
    g_EnttMgr.SaveEntts(filepath);

    snprintf(filepath, sizeof(filepath), "%s%s", levelDirPath_, "sounds.cfg");
    g_AssetMgr.SaveSounds(filepath);

    assert(pMap_);
    pMap_->SaveMap();

    LogMsg(LOG, "level (%s) was saved", levelName_);
}

//---------------------------------------------------------
// load a map from a file by input path
// and setup some params dependent on the map
//---------------------------------------------------------
void Game::LoadMap(const char* mapPath)
{
    if (pMap_ == nullptr)
        pMap_ = new Map();

    pMap_->LoadMap(mapPath);
    UpdateWorldSize();
}

//---------------------------------------------------------
// return the number of rendered items related to the layer
//---------------------------------------------------------
uint Game::GetNumRenderItems(const eLayerType layer) const
{
    assert(layer >= 0 && layer < NUM_LAYERS);
    return (uint)g_RenderLists[layer].items.size();
}

//---------------------------------------------------------
// return an ID of the main player
//---------------------------------------------------------
EntityID Game::GetPlayerId()
{
    return g_EnttMgr.GetPlayerId();
}


//==================================================================================
//==================================================================================
// 
//                             PRIVATE HELPERS
// 
//==================================================================================
//==================================================================================



//---------------------------------------------------------
// world size is dependent on the size of the map (has the same size)
//---------------------------------------------------------
void Game::UpdateWorldSize()
{
    assert(pMap_);
    g_GameData.iWorldSize = pMap_->GetMapSize();
    g_GameData.fWorldSize = ToVec2(g_GameData.iWorldSize);
}

//---------------------------------------------------------
// Desc:  load level's common data from file by filepath
//---------------------------------------------------------
void Game::LoadLevelMetadata(const char* filepath, char(*outMapPath)[128])
{
    assert(filepath && filepath[0] != '\0');
    assert(outMapPath && *outMapPath);

    int count = 0;
    char buf[128];
    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);


    fgets(buf, sizeof(buf), fp);
    assert(strcmp(buf, "level {\n") == 0);

    // level's name
    char lvlName[64];
    count = fscanf(fp, "\tname: %s\n", lvlName);
    assert(count == 1);
    assert(strcmp(lvlName, levelName_) == 0);

    // level's map (path)
    count = fscanf(fp, "\tmap: %s", outMapPath);
    assert(count == 1);

    Vec2i camPadding;
    FileReadInt2(fp, "camera_pad:", &camPadding.x);
    SetCameraPadding(camPadding);

    fclose(fp);
}

//---------------------------------------------------------
// sandbox is a basic empty level
//---------------------------------------------------------
void Game::LoadLevelSandbox(const GameInit& gameInit)
{
    ResetLevel();

    //
    // create an empty map
    //
    const Vec2i numMapCells = { 20, 20 };
    assert(pMap_ == nullptr);
    pMap_ = new Map();
    pMap_->CreateNewMap(levelName_, numMapCells.x, numMapCells.y);
    UpdateWorldSize();

    //CreatePlayer();
    //CreateFog();

    // hacky update of the animations
    g_EnttMgr.Update(1.0f);

    // create prefabs which are used for instantiation of the entities (in the editor)
    CreatePrefabs();

    //
    // load fonts
    //
    TexID dbgFontTexId  = g_AssetMgr.GetTexId(gameInit.dbgFontName);
    TexID gameFontTexId = g_AssetMgr.GetTexId(gameInit.gameFontName);
    
    g_Text.InitFont(FONT_TYPE_DEBUG, dbgFontTexId,  gameInit.dbgFontDataPath);
    g_Text.InitFont(FONT_TYPE_GAME,  gameFontTexId, gameInit.gameFontDataPath);
    g_Text.SetFontType(FONT_TYPE_GAME);
}

//---------------------------------------------------------
// cleanup and some init before switching the level (or creation a new one)
//---------------------------------------------------------
void Game::ResetLevel()
{
    // before level loading we release all the prev data
    if (pMap_)
    {
        pMap_->ReleaseMap();
        SafeDelete(pMap_);
    }

    // reinit default assets (the "dummy" texture, animation, etc.)
    g_AssetMgr.ClearData();
    g_AssetMgr.Init();

    g_EnttMgr.ClearData();
    g_EnttMgr.CreateDummyStuff();
    g_EventMgr.ClearEventsQueue();

}

//---------------------------------------------------------
// manually generate prefabs
//---------------------------------------------------------
void Game::CreatePrefabs()
{
    CreateAllPrefabs();

    CreatePrefabTeleport(g_EventMgr.GetEventIdByName("teleport_dungeon"),   "dungeon");
    CreatePrefabTeleport(g_EventMgr.GetEventIdByName("teleport_meadows"),   "meadows");
    CreatePrefabTeleport(g_EventMgr.GetEventIdByName("teleport_graveyard"), "graveyard");
}

//---------------------------------------------------------
// save some common data related to this level
//---------------------------------------------------------
void Game::SaveLevelMetadata(const char* filepath)
{
    assert(filepath && filepath[0] != '\0');
    
    char mapPath[128];
    snprintf(mapPath, sizeof(mapPath), "%s%s.map", pathToMapsDir, pMap_->GetMapName());

    FILE* fp = fopen(filepath, "w");
    if (!fp)
    {
        LogErr(LOG, "can't open file for level metadata saving: %s", filepath);
        return;
    }

    fprintf(fp, "level {\n");
    fprintf(fp, "\tname:       %s\n", levelName_);
    fprintf(fp, "\tmap:        %s\n", mapPath);
    fprintf(fp, "\tcamera_pad: %d %d\n", GetCameraPadding().x, GetCameraPadding().y);
    fprintf(fp, "}\n");

    fclose(fp);
}

//---------------------------------------------------------
// initialize all the LUA related stuff
//---------------------------------------------------------
bool Game::InitLua()
{
    g_pLuaState = luaL_newstate();        // opens Lua
    lua_State* L = g_pLuaState;

    // bind a pointer to the game instance
    lua_newtable(L);
    lua_pushlightuserdata(L, this);
    lua_setfield(L, -2, "pGame");
    lua_setglobal(L, "game_ctx");

    luaL_openlibs(L);           // opens the std libs
    LuaLoadSysLib(L);           // opens custom libs
    LuaLoadGameLib(L);          
    LuaLoadInputLib(L);         
    LuaLoadEntityLib(L);
    LuaLoadSoundLib(L);
    LuaLoadEnemyLib(L);
    LuaLoadPlayerLib(L);
    LuaLoadTextLib(L);


    //LuaRunInterpreter(L);
    
    //
    // before loading of scripts we register bunch of global enumeration values
    //

    // the same as eEnttState
    const EnumValue enttStates[] = 
    {
        { "ENTT_IDLE",   ENTT_IDLE },
        { "ENTT_MOVE",   ENTT_MOVE },
        { "ENTT_ATTACK", ENTT_ATTACK },
        { "ENTT_DEATH",  ENTT_DEATH },
        { "ENTT_DAMAGE", ENTT_DAMAGE },
        { "ENTT_BLOCK",  ENTT_BLOCK },
    };

    // the same as eAnimationType
    const EnumValue spriteAnimTypes[] = 
    {
        { "ANIM_TYPE_IDLE",   ANIM_TYPE_IDLE },     
        { "ANIM_TYPE_MOVE",   ANIM_TYPE_MOVE },     
        { "ANIM_TYPE_ATTACK", ANIM_TYPE_ATTACK },   
        { "ANIM_TYPE_DEATH",  ANIM_TYPE_DEATH },    
        { "ANIM_TYPE_DAMAGE", ANIM_TYPE_DAMAGE },   
        { "ANIM_TYPE_BLOCK",  ANIM_TYPE_BLOCK },    
    };

    // the same as eAIState
    const EnumValue aiStates[] =
    {
        { "AI_IDLE",    AI_IDLE },
        { "AI_MOVE",    AI_MOVE },
        { "AI_ATTACK",  AI_ATTACK },
        { "AI_DEATH",   AI_DEATH },
        { "AI_DAMAGE",  AI_DAMAGE },
        { "AI_BLOCK",   AI_BLOCK },
        { "AI_CHASE",   AI_CHASE },
    };

    // the same as eTextPosFlags
    const EnumValue textFlags[] =
    {
        { "TEXT_CENTER_X",  TEXT_CENTER_X },
        { "TEXT_CENTER_Y",  TEXT_CENTER_Y },
        { "TEXT_SHADOWED",  TEXT_SHADOWED },
        { "TEXT_FADED",     TEXT_FADED },
    };

    // the same as eEnemyType
    const EnumValue enemyTypes[] =
    {
        { "ENEMY_TYPE_BAT",      ENEMY_TYPE_BAT },
        { "ENEMY_TYPE_SKELETON", ENEMY_TYPE_SKELETON },
        { "ENEMY_TYPE_SPIDER",   ENEMY_TYPE_SPIDER },
        { "ENEMY_TYPE_GOBLIN",   ENEMY_TYPE_GOBLIN },
    };

    // the same as eColliderType
    const EnumValue colliderTypes[] =
    {
        { "COLLIDER_BOX",       COLLIDER_BOX },
        { "COLLIDER_CIRCLE",    COLLIDER_CIRCLE },
    };

    // the same as eFontType
    const EnumValue fontTypes[] =
    {
        { "FONT_TYPE_GAME",     FONT_TYPE_GAME },
        { "FONT_TYPE_DEBUG",    FONT_TYPE_DEBUG },
        { "FONT_TYPE_DIALOG",   FONT_TYPE_DIALOG },
    };

    // the same as eGameState
    const EnumValue gameStates[] =
    {
        { "GAME_STATE_RUN",         MODE_GAME },
        { "GAME_STATE_EDITOR",      MODE_EDITOR },
        { "GAME_STATE_SANDBOX",     MODE_SANDBOX },
        { "GAME_STATE_MENU",        MODE_MENU },
    };
    

    STATIC_ASSERT(ARRAY_SIZE(enttStates)      == NUM_ENTT_STATES);
    STATIC_ASSERT(ARRAY_SIZE(spriteAnimTypes) == NUM_ANIM_TYPES);
    STATIC_ASSERT(ARRAY_SIZE(aiStates)        == NUM_AI_STATES);
    STATIC_ASSERT(ARRAY_SIZE(aiStates)        == NUM_AI_STATES);
    STATIC_ASSERT(ARRAY_SIZE(textFlags)       == NUM_TEXT_FLAGS);
    STATIC_ASSERT(ARRAY_SIZE(enemyTypes)      == NUM_ENEMY_TYPES);
    STATIC_ASSERT(ARRAY_SIZE(colliderTypes)   == NUM_COLLIDER_TYPES);
    STATIC_ASSERT(ARRAY_SIZE(fontTypes)       == NUM_FONT_TYPES);    
    STATIC_ASSERT(ARRAY_SIZE(gameStates)      == NUM_GAME_STATES);

    LuaRegEnumeration(enttStates,      NUM_ENTT_STATES);
    LuaRegEnumeration(spriteAnimTypes, NUM_ANIM_TYPES);
    LuaRegEnumeration(aiStates,        NUM_AI_STATES);    
    LuaRegEnumeration(textFlags,       NUM_TEXT_FLAGS);
    LuaRegEnumeration(enemyTypes,      NUM_ENEMY_TYPES);
    LuaRegEnumeration(colliderTypes,   NUM_COLLIDER_TYPES);
    LuaRegEnumeration(fontTypes,       NUM_FONT_TYPES);
    LuaRegEnumeration(gameStates,      NUM_GAME_STATES);

    // load scripts by itself
    LoadLuaScripts();

    return true;
}

//---------------------------------------------------------
// gather all colliders on the scene and use them to update obstacles in AI grid
//---------------------------------------------------------
void Game::UpdateObstaclesInAIGrid()
{
     cvector<Recti> obstacles;
     obstacles.reserve(128);

    for (const Entity* pEntt : g_EnttMgr.GetEntts())
    {
        assert(pEntt);
        const Collider* pCollider = pEntt->GetComponent<Collider>();

        // entt doesn't have a collider at all
        if (!pCollider)
            continue;

        // we can move through this collider, so skip it
        if (!pCollider->IsSolid())
            continue;


        switch (pCollider->GetType())
        {
            case COLLIDER_BOX:
            {
                obstacles.push_back(pCollider->GetBoxInWorld());
                break;
            }
            case COLLIDER_CIRCLE:
            {
                const CircleFixed c = pCollider->GetCircleInWorld();
                const Recti r = { c.cx-c.r, c.cx+c.r, c.cy-c.r, c.cy+c.r };
                obstacles.push_back(r);
                break;
            }
            default:
            {
                LogErr(LOG, "invalid collider's type");
            }
        }
    }
    
    if (!obstacles.empty())
        g_AIPathFinding.UpdateObstacles(obstacles.data(), obstacles.size());
}
