/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:   sound.cpp
    Desc:       implementation of a wrapper for sound stuff
    Created:    13.07.2026
\**********************************************************************************/
#include "sound.h"
#include "log.h"
#include "consts.h"
#include "mem_helpers.h"

#include <miniaudio.h>
#include <assert.h>




#include <stdio.h>
#pragma warning (disable : 4996)

// sound engine
static ma_engine s_SoundEngine;
static bool s_bEngineInit = false;

//---------------------------------------------------------
// called only once to init the sound engine for later using for all the particular sounds
//---------------------------------------------------------
bool Sound::InitSoundEngine()
{
    if (s_bEngineInit == true)
        return true;

    if (ma_engine_init(NULL, &s_SoundEngine) != MA_SUCCESS)
    {
        LogErr(LOG, "failed to init the sound engine");
        return false;
    }

    s_bEngineInit = true;
    
    LogMsg(LOG, "sound engine is initialized");
    return true;
}

//---------------------------------------------------------
//---------------------------------------------------------
Sound::~Sound()
{
    ma_sound_uninit(pSound_);
    SafeDelete(pSound_);
}

//---------------------------------------------------------
// Desc:  init a sound loading it from a file
// Args:  id   - a unique identifier for this sound object
//        path - a path to the sound file
//---------------------------------------------------------
bool Sound::LoadFromFile(SoundID id, const char* path) 
{
    if (!path || path[0] == '\0')
    {
        LogErr(LOG, ERR_EMPTY_PATH);
        return false;
    }

    if (pSound_)
    {
        LogErr(LOG, "the sound object is already initialized, you can't load another sound file: %s", path);
        return false;
    }

    pSound_ = new ma_sound();


#if 0   // read .OGG files

    FILE* fp = fopen("assets/sounds/dummy.ogg", "rb");
    assert(fp);

    fseek(fp, 0, SEEK_END);
    long len = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    uint8* mem = new uint8[len];

    size_t r = fread(mem, 1, len, fp);

    ma_decoder decoder;
    ma_result res = ma_decoder_init_memory(mem, len, NULL, &decoder);
    if (res != MA_SUCCESS)
    {
        LogErr(LOG, "can't init a sound from file (%s), err: %s", path, ma_result_description(res));
    }


    delete[] mem;

#else   // read .WAV files

    ma_decoder decoder;
    ma_result res = ma_decoder_init_file(path, NULL, &decoder);
    
    res = ma_sound_init_from_file(&s_SoundEngine, 
                                          path, 
                                          //0,
                                          MA_SOUND_FLAG_DECODE, 
                                          NULL, 
                                          NULL, 
                                          pSound_);
#endif

    if (res != MA_SUCCESS)
    {
        LogFatal(LOG, "can't init a sound from file (%s), err: %s", path, ma_result_description(res));
    }

    id_ = id;
    return true;
}

//---------------------------------------------------------
// play this sound
//---------------------------------------------------------
void Sound::Play(void) 
{
    assert(pSound_);
    if (ma_sound_start(pSound_) != MA_SUCCESS)
    {
        LogErr(LOG, "can't play a sound (id: %d)", (int)id_);
    }
}

//---------------------------------------------------------
// stop this sound
//---------------------------------------------------------
void Sound::Stop(void)
{
    assert(pSound_);
    ma_sound_stop(pSound_);
}

//---------------------------------------------------------
// set/get a volume for this sound
//---------------------------------------------------------
void Sound::SetVolume(const float volume)
{
    assert(pSound_);
    ma_sound_set_volume(pSound_, volume);
}

float Sound::GetVolume() const
{
    assert(pSound_);
    return ma_sound_get_volume(pSound_);
}

//---------------------------------------------------------
// enable/disable looping for this sound
//---------------------------------------------------------
void Sound::SetLooping(bool bLooping) 
{
    assert(pSound_);
    ma_sound_set_looping(pSound_, bLooping);
}

