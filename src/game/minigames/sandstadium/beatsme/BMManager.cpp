// Beats Me: The tracks of notes: a track keeps timed notes and listeners, moves a cursor through
// the notes and tells the listeners about each one passed. Also the object the manager's think part
// runs on.
// The file name is made up (the original's isn't known), and so are the names.

#include "game/minigames/sandstadium/beatsme/BM_ComputerPlayer.h"
#include "game/minigames/sandstadium/beatsme/BMManager.h"
#include "game/minigames/sandstadium/beatsme/BMPlayer.h"
#include "game/minigames/sandstadium/beatsme/IThink_BM_Manager.h"
#include "game/minigames/sandstadium/beatsme/IThink_BM_Player.h"
#include <new>

// 0x80208D18
BMManager::BMManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0)
{
}

// 0x80208D60
BMManager::~BMManager()
{
}

// 0x80208DC8
bool BMManager::Init(World* a_world, ObjectData* a_data)
{
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_BM_Manager(this, a_data);
    return true;
}

// 0x80208E14
bool BMManager::Unload()
{
    return GameObject::Unload();
}

// 0x80208E34
void BMManager::OnLoaded()
{
    GameObject::OnLoaded();
}

// 0x80208E54
IThink_BM_Manager* BMManager::GetManagerPart()
{
    return static_cast<IThink_BM_Manager*>(m_think);
}

// 0x80208E5C
int BM_CompareEventPointers(const void* a_first, const void* a_second)
{
    BM_TrackEvent* first = *(BM_TrackEvent* const*)a_first;
    BM_TrackEvent* second = *(BM_TrackEvent* const*)a_second;
    return BM_CompareEvents(first, second);
}

// 0x80208E94
int BM_CompareEvents(const BM_TrackEvent* const& a_first, const BM_TrackEvent* const& a_second)
{
    if (a_first->m_time < a_second->m_time) {
        return -1;
    }
    return a_first->m_time > a_second->m_time;
}

// 0x80208EC0
// Over once everyone is done with the last note, or the time has run out
bool BM_Track::IsOver()
{
    if (m_events.m_size != 0 && m_events.m_data[m_events.m_size - 1].IsDone(m_playerMask)) {
        return true;
    }
    return m_cursor.m_time >= m_length;
}

// 0x80208F34
float BM_Track::GetTimeLeft()
{
    if (m_events.m_size != 0) {
        return m_events[m_events.m_size - 1].m_time - m_cursor.m_time;
    }
    return m_length - m_cursor.m_time;
}

// 0x80208F70
BM_TrackEvent* BM_Track::GetLastEvent()
{
    if (m_events.m_size != 0) {
        return &m_events.m_data[m_events.m_size - 1];
    }
    return 0;
}

// 0x80208F98
void BM_Track::Rewind()
{
    for (unsigned int i = 0; i < m_events.m_size; i++) {
        m_events.m_data[i].ClearPlayers();
    }
    m_cursor.m_next = 0;
    m_cursor.m_time = 0.0f;
    m_secondCursor.m_next = 0;
    m_secondCursor.m_time = 0.0f;
}

// 0x80209014
BM_Track::BM_Track()
    : m_playerMask(0), m_length(0.0f), m_beatLength(0.0f), m_minGap(0.0f)
{
    m_listeners.Resize(4);
    m_listeners.Resize(0);
}

// 0x802090E8
void BM_Track::FindMinGap()
{
    m_minGap = 100.0f;
    if (m_events.m_size != 0) {
        for (unsigned int i = 0; i < m_events.m_size - 1; i++) {
            float gap = m_events[i + 1].m_time - m_events[i].m_time;
            m_minGap = m_minGap < gap ? m_minGap : gap;
            if (gap < 0.0f) {
                break;
            }
        }
    }
    if (m_minGap < 0.0f) {
        m_events.Resize(0);
    }
}

// 0x802091C0
BM_TrackEvent* BM_Track::GetNextEvent()
{
    if (m_cursor.m_next < m_events.m_size) {
        return &m_events.m_data[m_cursor.m_next];
    }
    return 0;
}

// 0x802091E8
void BM_Track::SetListener(BM_TrackListener& a_listener, bool a_add)
{
    if (a_add) {
        if (m_listeners.Find(&a_listener) == -1) {
            m_listeners.Add(&a_listener);
        }
    } else {
        m_listeners.Remove(&a_listener);
    }
}

// 0x80209338
void BM_Track::Advance(float a_dt)
{
    AdvanceCursor(a_dt, &m_cursor.m_time, &m_cursor.m_next, 0);
}

// 0x80209364
void BM_Track::AdvanceCursor(float a_dt, float* a_time, unsigned int* a_index, int a_mode) const
{
    *a_time += a_dt;
    if (a_dt < 0.0f) {
        return;
    }
    while (*a_index < m_events.Size() && m_events[*a_index].m_time < *a_time) {
        for (unsigned int i = 0; i < m_listeners.Size(); i++) {
            BM_TrackListener* listener = m_listeners[i];
            if (listener != 0) {
                // (this function is const, the listeners' functions take the note as not const)
                switch (a_mode) {
                case 0:
                    listener->OnTrackEvent(const_cast<BM_TrackEvent*>(&m_events[*a_index]));
                    break;
                case 1:
                    listener->fn_vt0C(const_cast<BM_TrackEvent*>(&m_events[*a_index]));
                    break;
                }
            }
        }
        (*a_index)++;
    }
}

// 0x80209484
void BM_Track::FindEvents(int a_type, Array<BM_TrackEvent*>* a_events, float a_ahead,
                          float a_window)
{
    a_events->Resize(0);
    if (m_events.m_size == 0) {
        return;
    }
    unsigned int last = m_events.m_size - 1;
    int start = m_cursor.m_next < last ? m_cursor.m_next : last;
    float time = m_cursor.m_time + a_ahead;
    float earliest = time - a_window;
    float latest = time + a_window;
    for (int i = start; i >= 0; i--) {
        BM_TrackEvent* event = &m_events[i];
        if (event->m_time >= earliest && event->m_time <= latest && event->m_type == a_type) {
            a_events->Add(event);
        }
        if (event->m_time < earliest) {
            break;
        }
    }
    for (int i = m_cursor.m_next + 1; i < (int)m_events.m_size; i++) {
        BM_TrackEvent* event = &m_events[i];
        if (event->m_time >= earliest && event->m_time <= latest && event->m_type == a_type) {
            a_events->Add(event);
        }
        if (event->m_time > latest) {
            break;
        }
    }
}

// 0x80209658
void BM_Track::AddEvent(int a_type, float a_time)
{
    m_events.Add(BM_TrackEvent(a_type, a_time));
}

// 0x802096E0
void BM_Track::SetLength(float a_length)
{
    m_length = a_length;
}

// 0x802096E8
void BM_Track::SetPlayerBit(unsigned int a_mask, bool a_isPlaying)
{
    if (a_isPlaying) {
        m_playerMask |= a_mask;
    } else {
        m_playerMask &= ~a_mask;
    }
}

// 0x80209710
void BM_Track::ReserveEvents(unsigned int a_count)
{
    m_events.Resize(a_count);
    m_events.Resize(0);
}

// 0x80209784
BM_TrackEvent::BM_TrackEvent(int a_type, float a_time) : m_type(a_type), m_time(a_time), m_doneMask(0), m_hitMask(0)
{
}

// 0x8020979C
void BM_TrackEvent::ClearPlayers()
{
    m_doneMask = 0;
    m_hitMask = 0;
}

// 0x802097AC
void BM_TrackEvent::MarkDone(unsigned int a_mask, bool a_isHit)
{
    m_doneMask |= a_mask;
    if (a_isHit) {
        m_hitMask |= a_mask;
    }
}

// 0x802097D0
bool BM_TrackEvent::IsDone(unsigned int a_mask) const
{
    return (m_doneMask & a_mask) == a_mask;
}
