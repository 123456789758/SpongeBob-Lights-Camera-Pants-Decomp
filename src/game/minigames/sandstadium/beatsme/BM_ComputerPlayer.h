#ifndef GAME_BM_COMPUTERPLAYER_H
#define GAME_BM_COMPUTERPLAYER_H

#include "game/minigames/sandstadium/beatsme/BMManager.h"
#include "engine/util/HeapList.h"

class IThink_BM_Player;

// Beats Me: The computer player (BM_ComputerPlayer.cpp), Squilliam's too: it listens to the track,
// presses for each note a little early or late, and remembers its last presses.
// The file name is made up (the original's isn't known), and so are the names.

// A press: the instrument (a BM_NOTE_, or 2 for none) and the note's time
struct BM_Press {
    BM_Press() : m_type(2), m_time(-3.40282347e+38f) {}
    /* 0x00 */ int m_type;
    /* 0x04 */ float m_time;
};

// How much later than the note a press is made (negative: earlier)
struct BM_PressError {
    BM_PressError() : m_time(0.0f), m_isOff(false) {}
    /* 0x00 */ float m_time;
    /* 0x04 */ bool m_isOff;  // never set; no press is made if it is
};

class BM_ComputerPlayer : public BM_TrackListener {
public:
    BM_ComputerPlayer();
    // 0x80208C74
    virtual ~BM_ComputerPlayer() {}
    virtual void OnTrackEvent(BM_TrackEvent* a_event);

    void Start();
    void SetState(int a_state);
    void ClearPressed();
    void Update(float a_dt);
    // The player has made the press
    void OnPressed();
    void Think();
    // Schedules the press for a note if it's time (a_mode isn't used)
    bool PressIfDue(BM_TrackEvent* a_event, BM_PressError* a_error, int a_mode);
    // Picks the next press's timing error (and, if a_isNewPhrase, the phrase's kind of error)
    void PickError(bool a_isNewPhrase);
    void SetPlaying(bool a_isPlaying);
    // Forgets the notes and the presses
    void ForgetEvents();
    // Schedules the press for the held note
    void PressHeldEvent();
    // The track time left until it should press for a note
    float GetTimeUntilPress(BM_TrackEvent* a_event, BM_PressError* a_error);
    // Presses for a note after a_delay seconds
    void SchedulePress(BM_TrackEvent* a_event, float a_delay);
    // How long before the instrument is touched the press for a kind of note is made
    float GetContactLead(int a_noteType);
    bool PickIsOnTime();
    // The skill, 0 to 1
    float GetClampedSkill();
    IThink_BM_Manager* GetManager();
    void SetPlayerObject(const GameObjectHandle& a_handle);
    // The player think part it presses for
    IThink_BM_Player* GetPlayer() const;

    /* 0x04 */ int m_state;                    // 1 once started; nothing else reads it
    /* 0x08 */ float m_stateTime;
    /* 0x0C */ float m_time;
    /* 0x10 */ bool m_isPrimaryPressed;        // at this update
    /* 0x11 */ bool m_isSecondaryPressed;
    /* 0x14 */ int m_numPresses;               // not read
    /* 0x18 */ BM_TrackEvent* m_heldEvent;     // a note passed, still to be pressed for
    /* 0x1C */ BM_TrackEvent* m_lastEvent;     // the last note a press was scheduled for
    /* 0x20 */ BM_Press m_nextPress;
    /* 0x28 */ bool m_hasNextPress;
    /* 0x2C */ float m_pressTime;              // in m_time
    /* 0x30 */ bool m_isWrongInstrument;       // not read
    /* 0x34 */ BM_PressError m_error;          // the next press's
    /* 0x3C */ BM_PressError m_heldError;      // the held note's
    /* 0x44 */ int m_errorSide;                // the phrase's errors are late (0) or early (1)
    /* 0x48 */ bool m_isOnTime;                // no errors this phrase
    /* 0x4C */ HeapList<BM_Press> m_presses;   // the last presses in a row of one instrument
    /* 0x54 */ GameObjectHandle m_player;
    /* 0x58 */ float m_maxError;
    /* 0x5C */ float m_maxErrorBeats;
};

#endif
