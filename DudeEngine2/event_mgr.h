/**********************************************************************************\

    ******    **    **  ******    ********   
    **    **  **    **  **    **  **      
    **    **  **    **  **    **  **    
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **    
    ******     ******   ******    ********

    Filename: event_mgr.h
    Desc:     a manager for events;
              here we register events, bind listeners to them, and trigger events

    Created:  26.05.2026 by DimaSkup
\**********************************************************************************/
#ifndef EVENT_MGR_H
#define EVENT_MGR_H

#include "types.h"
#include "cvector.h"


// make code easier to read...
static const EventData* NO_ADDITIONAL_DATA = nullptr;       // pass it into TriggerEvent if you don't need any additional data for the event
static const float      NO_DELAY = 0.0f;                    // trigger event immediately (on this / next frame)

//---------------------------------------------------------

struct Event
{
    // events can be dispatched immediately or delayed for a specified amount 
    // of time. If a delay is necessary this field is stamped with the time
    // the message should be dispatched
    double dispatchTime;

    // additional data for this event (not required)
    EventData data;

    // unique identifier of this event
    EventID   id;
};

//---------------------------------------------------------
// class name:  GameEvent
// desc:        a single event which has its own set of listeners (handlers)
//---------------------------------------------------------
class GameEvent
{
private:
    struct FuncName
    {
        char name[MAX_LEN_EVENT_LISTENER_NAME];
    };

private:
    static const int MAX_NUM_LISTENERS = 4;

    // names of Lua-functions which are listening to this event
    FuncName listeners_[MAX_NUM_LISTENERS];
    int numListeners_ = 0;

public:
    GameEvent();

    void AddListener    (const char* funcName);
    void RemoveListener (const char* funcName);

    void Notify         (const EventData* pData);

    int GetNumListeners() const { return numListeners_; }
};

//---------------------------------------------------------
// class name:  EventMgr
// desc:        storage for events; functional for events registration,
//              binding listeners to them and posting events
//---------------------------------------------------------
class EventMgr
{
private:
    cvector<EventName>  eventNames_;        // names of registered events
    cvector<EventID>    ids_;               // ids of registered events
    cvector<GameEvent>  events_;            // registered events
    const EventData*    pEventData_;        // a ptr to data of currently handled event (or nullptr if no data for event is passed)
    EventID             eventId_ = 0;

    // events queue (a ring buffer)
    static const int MAX_EVENTS = 32;
    static Event s_EventsQueue_[MAX_EVENTS];

public:
    EventMgr();

    const Event* GetNextEvent();
    void         PostEvent(const EventID eventId, const float delay, const EventData* pData);
    void         PostEvent(const char* eventName, const float delay, const EventData* pData);

    EventID      GetEventIdByName(const char* eventName) const;
    const char*  GetEventNameById(const EventID id)      const;
                 
    EventID      Subscribe  (const char* eventName, const char* luaListenerName);
    void         Unsubscribe(const char* eventName, const char* luaListenerName);
                 
    void         TriggerEvent(const EventID id, const EventData* pData);

    cvector<Event>& GetDelayedEvents();

    void         ClearEventsQueue();

    const cvector<EventName>& GetEventsNames(void) const;
    const cvector<EventID>&   GetEventsIds(void)   const;

    // get data of the currently handled event
    const EventData*          GetEventData(void)   const { return pEventData_; }

private:
    index GetIdxByName(const char* eventName) const;
    index GetIdxById  (const EventID id) const;
};

//---------------------------------------------------------
// global instance of the EventMgr
//---------------------------------------------------------
extern EventMgr g_EventMgr;

#endif