#ifndef GAME_BMMANAGER_H
#define GAME_BMMANAGER_H

#include "engine/objects/ScriptedObject.h"
#include "engine/memory/EngineHeap.h"
#include "engine/util/SharedString.h"
#include "engine/EngineTypes.h"
#include "engine/util/StringKeyTableCode.h"
#include "game/system/GameObjectType.h"

// Beats Me: The tracks of notes the players repeat, what listens to them, and the object the
// manager's think part runs on (BMManager.cpp).
// The file name is made up (the original's isn't known), and so are the names.

class IThink_BM_Manager;

// The two instruments' notes
enum { BM_NOTE_PRIMARY, BM_NOTE_SECONDARY };

// A note on a track
struct BM_TrackEvent {
    BM_TrackEvent() {}
    BM_TrackEvent(int a_type, float a_time);
    // Clears who has dealt with it
    void ClearPlayers();
    // The players in a_mask are done with it, and hit it if a_isHit
    void MarkDone(unsigned int a_mask, bool a_isHit);
    // Whether all the players in a_mask are done with it
    bool IsDone(unsigned int a_mask) const;

    /* 0x00 */ int m_type;  // BM_NOTE_PRIMARY or BM_NOTE_SECONDARY
    /* 0x04 */ float m_time;
    /* 0x08 */ unsigned int m_doneMask;  // a bit per player: who has hit it or let it pass
    /* 0x0C */ unsigned int m_hitMask;   // a bit per player: who has hit it
};

// Told about the notes a track passes
class BM_TrackListener {
public:
    virtual void OnTrackEvent(BM_TrackEvent* a_event) = 0;
    // 0x80208C70
    virtual void fn_vt0C(BM_TrackEvent* a_event) {}  // nothing calls it
    // 0x80208C28
    virtual ~BM_TrackListener() {}
};

// The object the manager's think part runs on
class BMManager : public ScriptedObject {
public:
    BMManager(const GameObjectHandle& a_handle);
    virtual ~BMManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x80209A80
    virtual unsigned int GetType() { return GOT_BM_MANAGER; }

    IThink_BM_Manager* GetManagerPart();
};

// Where a track has got to: the time and the next note
struct BM_TrackCursor {
    BM_TrackCursor() : m_time(0.0f), m_next(0) {}
    /* 0x00 */ float m_time;
    /* 0x04 */ unsigned int m_next;
};

// A phrase to play: notes in order of time. Its times run faster or slower with the song's tempo.
class BM_Track {
public:
    BM_Track();

    float GetBeatLength() const { return m_beatLength; }
    bool IsOver();
    // The time left to the last note
    float GetTimeLeft();
    // NULL if it has none
    BM_TrackEvent* GetLastEvent();
    void Rewind();
    // Finds the shortest time between notes (and drops them all if they're out of order)
    void FindMinGap();
    // NULL at the end
    BM_TrackEvent* GetNextEvent();
    void SetListener(BM_TrackListener& a_listener, bool a_add);
    void Advance(float a_dt);
    // Moves a time and index on, telling the listeners about the notes passed
    void AdvanceCursor(float a_dt, float* a_time, unsigned int* a_index, int a_mode) const;

    // Puts the notes of a type within a_window of a_ahead from now into a_events
    void FindEvents(int a_type, Array<BM_TrackEvent*>* a_events, float a_ahead, float a_window);
    void AddEvent(int a_type, float a_time);
    void SetLength(float a_length);
    // Adds or removes players who have to deal with the notes
    void SetPlayerBit(unsigned int a_mask, bool a_isPlaying);
    void ReserveEvents(unsigned int a_count);
    const Array<BM_TrackEvent>& GetEvents() const { return m_events; }

    /* 0x00 */ BM_TrackCursor m_cursor;
    /* 0x08 */ BM_TrackCursor m_secondCursor;  // only rewound
    /* 0x10 */ Array<BM_TrackListener*> m_listeners;
    /* 0x20 */ unsigned int m_playerMask;  // a bit per player: who is playing it
    /* 0x24 */ Array<BM_TrackEvent> m_events;
    /* 0x34 */ float m_length;
    /* 0x38 */ float m_beatLength;  // the file's beatLength: a quarter of a beat of the song
    /* 0x3C */ float m_minGap;      // the shortest time between two notes
    /* 0x40 */ String m_name;
};

// A track's index by its name
struct BM_TrackTable : public StringKeyTable<int> {
    // 0x8020D6B0
    BM_TrackTable() : StringKeyTable<int>(16) {}
};

// Compare two notes' times (for qsort)
int BM_CompareEventPointers(const void* a_first, const void* a_second);
int BM_CompareEvents(const BM_TrackEvent* const& a_first, const BM_TrackEvent* const& a_second);

#endif
