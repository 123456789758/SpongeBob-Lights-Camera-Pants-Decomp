// Beats Me: The computer player: it takes the notes its track passes, decides when to press for
// them (a little early or late, less with more skill) and keeps the last few presses.
// The file name is made up (the original's isn't known), and so are the names.

#include "game/minigames/sandstadium/beatsme/BM_ComputerPlayer.h"
#include "game/camera/CameraTrack.h"
#include <new>
#include "game/minigames/sandstadium/beatsme/BMPlayer.h"
#include "game/minigames/sandstadium/beatsme/IThink_BM_Manager.h"
#include "game/minigames/sandstadium/beatsme/IThink_BM_Player.h"

#include <cstdlib>
#include "game/util/MotionUtil.h"

#pragma explicit_zero_data on
// The skill is kept between these
static float s_minSkill = 0.0f;
static float s_maxSkill = 1.0f;
#pragma explicit_zero_data off

// 0x80207C28
BM_ComputerPlayer::BM_ComputerPlayer()
    : m_hasNextPress(false), m_pressTime(-100.0f), m_isWrongInstrument(false)
{
    m_numPresses = 0;
    m_state = 0;
    m_stateTime = 0.0f;
    m_time = 0.0f;
    m_lastEvent = 0;
    m_heldEvent = 0;
    m_errorSide = 0;
    m_isOnTime = false;
    m_maxError = 0.0f;
    ClearPressed();
}

// 0x80207CD8
void BM_ComputerPlayer::Start()
{
    SetState(1);
}

// 0x80207CFC
void BM_ComputerPlayer::SetState(int a_state)
{
    if (m_state == a_state) {
        return;
    }
    m_state = a_state;
    m_stateTime = 0.0f;
}

// 0x80207D18
void BM_ComputerPlayer::ClearPressed()
{
    m_isPrimaryPressed = false;
    m_isSecondaryPressed = false;
}

// 0x80207D28
void BM_ComputerPlayer::Update(float a_dt)
{
    ClearPressed();
    m_stateTime += a_dt;
    m_time += a_dt;
    Think();
    if (m_hasNextPress && m_time >= m_pressTime) {
        switch (m_nextPress.m_type) {
        case BM_NOTE_PRIMARY:
            m_isPrimaryPressed = true;
            break;
        case BM_NOTE_SECONDARY:
            m_isSecondaryPressed = true;
            break;
        }
    }
}

// 0x80207DC8
void BM_ComputerPlayer::OnPressed()
{
    if (m_hasNextPress) {
        if (m_presses.m_head != 0 && m_presses.m_tail->value.m_type != m_nextPress.m_type) {
            m_presses.Clear();
        }
        if (m_presses.Count() > 5) {
            m_presses.PopFront();
        }
        m_presses.PushBack(m_nextPress);
    }
    m_hasNextPress = false;
    m_numPresses++;
}

// 0x80207F38
void BM_ComputerPlayer::Think()
{
    if (GetPlayer() != 0 ? GetPlayer()->m_isPlaying : false) {
        BM_Track* track = GetPlayer() != 0 ? GetPlayer()->GetTrack() : 0;
        if (track != 0) {
            BM_TrackEvent* event = track->GetNextEvent();
            if (event != 0 && m_lastEvent != event) {
                PressIfDue(event, &m_error, 0);
            }
            if (m_heldEvent != 0 && PressIfDue(m_heldEvent, &m_heldError, 1)) {
                m_heldEvent = 0;
            }
        }
    }
}

// 0x80208008
bool BM_ComputerPlayer::PressIfDue(BM_TrackEvent* a_event, BM_PressError* a_error, int a_mode)
{
    if ((GetPlayer() != 0 ? GetPlayer()->GetTrack() : 0) == 0) {
        return false;
    }
    if (a_error->m_isOff) {
        return false;
    }
    if (GetTimeUntilPress(a_event, a_error) <= 0.0f) {
        m_heldEvent = 0;
        SchedulePress(a_event, 0.0f);
        return true;
    }
    return false;
}

// 0x802080D0
void BM_ComputerPlayer::OnTrackEvent(BM_TrackEvent* a_event)
{
    if (GetPlayer() != 0 ? GetPlayer()->m_isPlaying : false) {
        if (m_lastEvent != a_event && !PressIfDue(a_event, &m_error, 0)) {
            if (m_error.m_isOff) {
                m_heldEvent = 0;
            } else {
                m_heldEvent = a_event;
                m_heldError = m_error;
            }
            PickError(false);
        }
    }
}

// 0x80208204
void BM_ComputerPlayer::PickError(bool a_isNewPhrase)
{
    if (a_isNewPhrase) {
        m_errorSide = rand() % 2;
        m_isOnTime = PickIsOnTime();
    }
    m_error = BM_PressError();
    if (GetPlayer()->m_isSquilliam || m_isOnTime) {
        m_error = BM_PressError();
    } else if (!m_error.m_isOff) {
        float range = m_maxError * (1.0f - GetClampedSkill());
        m_error.m_time = RandRange(-range, range);
        if (m_errorSide % 2 == 0) {
            m_error.m_time = fabsf(m_error.m_time);
        } else {
            m_error.m_time = -fabsf(m_error.m_time);
        }
        IThink_BM_Manager* manager = GetManager();
        float stepsPerBeat = manager->GetStepsPerBeat();
        float beatTime = manager->GetStepTime();
        beatTime *= stepsPerBeat;
        float window = GetPlayer()->GetPressWindow();
        float limit = Greater(0.05f + window, m_maxErrorBeats * beatTime);
        m_error.m_time = Clamp(m_error.m_time, -limit, limit);
    }
}

// 0x802083B4
void BM_ComputerPlayer::SetPlaying(bool a_isPlaying)
{
    if (a_isPlaying) {
        m_numPresses = 0;
        PickError(true);
    }
}

// 0x8020857C
void BM_ComputerPlayer::ForgetEvents()
{
    m_heldEvent = 0;
    m_lastEvent = 0;
    m_presses.Clear();
}

// 0x802085E0
void BM_ComputerPlayer::PressHeldEvent()
{
    if (m_heldEvent != 0) {
        float time = GetTimeUntilPress(m_heldEvent, &m_heldError);
        SchedulePress(m_heldEvent, time / GetManager()->m_trackRate);
        m_heldEvent = 0;
    }
}

// 0x80208654
float BM_ComputerPlayer::GetTimeUntilPress(BM_TrackEvent* a_event, BM_PressError* a_error)
{
    BM_Track* track = GetPlayer() != 0 ? GetPlayer()->GetTrack() : 0;
    float time = track->m_cursor.m_time;
    float untilNote = a_event->m_time - (time + GetContactLead(a_event->m_type));
    return untilNote + a_error->m_time;
}

// The most that the presses in a row, or the time since the last one, weigh
static const float s_maxWeight = 5.0f;

// 0x802086E8
void BM_ComputerPlayer::SchedulePress(BM_TrackEvent* a_event, float a_delay)
{
    if (a_event == 0 || a_event == m_lastEvent) {
        return;
    }
    m_lastEvent = a_event;
    int hit;
    if (!IThink_BM_Player::GetHitForNote(a_event->m_type, &hit)) {
        return;
    }
    m_nextPress.m_type = a_event->m_type;
    m_nextPress.m_time = a_event->m_time;
    m_hasNextPress = true;
    m_pressTime = a_delay + m_time;
    m_isWrongInstrument = false;
    if (GetPlayer() != 0 && !GetPlayer()->m_isSquilliam) {
        float chance = GetPlayer()->GetWrongInstrumentChance();
        float timeSince = 3.40282347e+38f;
        BM_Press* last;
        int inARow = 0;
        if (m_presses.m_head != 0) {
            last = &m_presses.m_tail->value;
            if (last->m_type == a_event->m_type) {
                inARow = m_presses.Count();
            }
            BM_Track* track = GetPlayer() != 0 ? GetPlayer()->GetTrack() : 0;
            if (track != 0) {
                timeSince = track->m_cursor.m_time - last->m_time;
            }
        }
        float weight = 1.0f;
        if (inARow > 0) {
            float more = weight + (float)inARow;
            weight = weight > more ? weight : more;
        }
        if (timeSince > 0.0f) {
            float since = Lesser(s_maxWeight, timeSince);
            weight = weight > since ? weight : since;
        }
        if (weight > 1.0f) {
            chance = powf(chance, Lesser(s_maxWeight, weight));
        }
        if (RandRange(0.05f, 1.0f) < chance) {
            m_isWrongInstrument = true;
        }
    }
    PickError(false);
}

// 0x80208A84
float BM_ComputerPlayer::GetContactLead(int a_noteType)
{
    IThink_BM_Player* player = GetPlayer();
    int hit;
    if (player != 0 && IThink_BM_Player::GetHitForNote(a_noteType, &hit)) {
        return player->GetContactTime(hit) / player->m_playSpeed;
    }
    return 0.0f;
}

// 0x80208AF0
bool BM_ComputerPlayer::PickIsOnTime()
{
    return RandomFlipToFalse(GetClampedSkill(), 0.0f);
}

// 0x80208B18
float BM_ComputerPlayer::GetClampedSkill()
{
    return Clamp(GetPlayer()->GetSkill(), s_minSkill, s_maxSkill);
}

// 0x80208B64
IThink_BM_Manager* BM_ComputerPlayer::GetManager()
{
    return GetPlayer()->GetManagerObject()->GetManagerPart();
}

// 0x80208B8C
void BM_ComputerPlayer::SetPlayerObject(const GameObjectHandle& a_handle)
{
    m_player = a_handle;
    IThink_BM_Player* player = GetPlayer();
    m_maxError = player->m_botMaxError;
    m_maxErrorBeats = player->m_botMaxErrorBeats;
}

// 0x80208BD0
IThink_BM_Player* BM_ComputerPlayer::GetPlayer() const
{
    // (BMPlayer::GetPlayerPart, inlined)
    return static_cast<IThink_BM_Player*>(BM_GetPlayer(m_player)->m_think);
}
