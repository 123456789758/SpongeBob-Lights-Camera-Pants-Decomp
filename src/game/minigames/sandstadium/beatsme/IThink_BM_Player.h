#ifndef GAME_ITHINK_BM_PLAYER_H
#define GAME_ITHINK_BM_PLAYER_H

#include "game/players/IThinkPlayer.h"
#include "engine/objects/parts/IPfx.h"
#include "game/minigames/sandstadium/beatsme/BMManager.h"
#include "game/minigames/sandstadium/beatsme/BM_ComputerPlayer.h"
#include "game/minigames/sandstadium/beatsme/BMPlayer.h"
#include "game/minigames/sandstadium/beatsme/IThink_BM_Manager.h"
#include "game/minigames/sandstadium/beatsme/BM_Optional.h"
#include "engine/util/HeapList.h"
#include "game/players/StartPosition.h"

class gmMachine;
struct Struct_8020F96C;
class SoundInstance;

// Beats Me: A player's think part, Squilliam's too (IThink_BM_Player.cpp): presses instruments to the
// phrase's notes, plays the instrument animations and, as Squilliam, points at the next players.
// The file name is made up (the original's isn't known). The BM_ function names are real
// (scripts), the rest made up; unknown members keep their address names.

// The game actions it reads
enum {
    BM_ACTION_SECONDARY = 99,  // A
    BM_ACTION_PRIMARY = 100    // B
};

// What a press plays
enum { BM_HIT_NONE, BM_HIT_PRIMARY, BM_HIT_SECONDARY, BM_NUM_HITS };

// What a player is doing
enum { BM_PLAYER_PLAY, BM_PLAYER_POINT };

// A player's animations: turning to point at players (0 to 15, the bits of their start positions),
// idling and the instruments
enum BM_PlayerAnim {
    BM_ANIM_TURN_FIRST = 0,
    BM_ANIM_TURN_LAST = 15,
    BM_ANIM_IDLE,
    BM_ANIM_PRIMARY,
    BM_ANIM_PRIMARY2,
    BM_ANIM_SECONDARY,
    BM_ANIM_SECONDARY2,
    BM_NUM_ANIMS
};

struct IThink_BM_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ float m_botMaxError;       // the computer player's largest timing error
    /* 0xC8 */ float m_botMaxErrorBeats;  // and its limit, in beats
    /* 0xCC */ float m_pressWindow;       // at full skill
    /* 0xD0 */ float m_pressWindowScale;  // times that, at no skill
    /* 0xD4 */ const char* m_managerName;
    /* 0xD8 */ bool m_isSquilliam;
};

class IThink_BM_Player : public IThinkPlayer, public BM_TrackListener {
public:
    IThink_BM_Player();
    virtual ~IThink_BM_Player();
    virtual void Release();
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float a_dt);
    // 0x802101D0
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = BM_NUM_ANIMS;
        return m_anims;
    }
    virtual void NameAnimations();
    virtual void OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event);
    // The track passed a note
    virtual void OnTrackEvent(BM_TrackEvent* a_event);
    virtual void fn_vt0C(BM_TrackEvent* a_event);  // nothing calls it

    // Sets how many phrases it's to play in the round
    void SetTurns(int a_turns) {
        m_turnsLeft = a_turns;
        m_streak = 0;
    }
    // Its start position (asked of its script the first time)
    int GetStartPos() {
        if (m_startPos < 0) {
            m_startPos = GetStartPosition(GetPlayerObject());
        }
        return m_startPos;
    }
    // The manager's phrase track
    BM_Track* GetTrack();
    void SetPlaying(BM_Track* a_track, bool a_isPlaying);
    // Raises the animation speed if the instrument can't be reached between two notes
    void FitAnimSpeed(AnimControllerEntry* a_anim, float a_time);
    // Plays a BM_HIT_
    void Press(int a_hit);
    // The hit that answers a note (false if there's none)
    static bool GetHitForNote(int a_noteType, int* a_hit);
    // Takes the first note the press can still hit (false if there's none)
    bool HitNote(BM_Track* a_track, int a_hit);
    // How far from a note a press still takes it
    float GetPressWindow();
    // Deals with the notes that are too old to press for
    void DropOldNotes();
    bool IsPhraseDone();
    // Whether it has touched an instrument as often as the phrase has notes
    bool HasPlayedAllNotes();
    // Counts the phrases in a row it played or sat out
    void CountPhrase(bool a_isPlayed);
    void ForgetNotes();
    // Marks a note that's gone by done, hit or missed
    void ResolveNote(BM_TrackEvent* a_note);
    void CallOnInstrumentMissed(int a_noteType);
    static bool GetAnimForHit(int a_hit, int* a_anim);
    // How long into its animation a press touches the instrument
    float GetContactTime(int a_hit);
    bool FindContactTime(AnimControllerEntry* a_anim, float* a_time);
    void SetAnimBlendTimes();
    void SetState(int a_state, bool a_force);
    void UpdateState(float a_dt);
    // The pad's or the computer player's presses
    void HandleInput(float a_dt);
    void UpdateAnims(float a_dt);
    // Turns to point at the players
    void PointAt(const Array<GameObjectHandle>* a_players);
    bool IsPointing();
    void CallOnHighlightPlayerArea(bool a_isHighlighted);
    // NULL if there's no manager
    BMManager* GetManagerObject();
    float GetSkill();
    float GetWrongInstrumentChance();

    /* 0x3A0 */ AnimControllerEntry m_anims[BM_NUM_ANIMS];
    /* 0x790 */ int m_state;                  // BM_PLAYER_
    /* 0x794 */ float m_stateTime;
    /* 0x798 */ float m_timeSincePointing;    // not read
    /* 0x79C */ bool m_scriptedState;         // set by BM_SetScriptedState, not read
    /* 0x7A0 */ int m_hit;                    // the BM_HIT_ being played
    /* 0x7A4 */ bool m_isHitAnimStarted;
    /* 0x7A8 */ int m_hitAnim;
    /* 0x7AC */ bool m_hasHitAnim;            // not read
    /* 0x7B0 */ SoundInstance* m_sound;       // never set
    /* 0x7B4 */ float unk7B4;                 // set to 0, never read
    /* 0x7B8 */ bool unk7B8;                  // set to false, never read
    /* 0x7BC */ Array<GameObjectHandle> m_pointedPlayers;
    /* 0x7CC */ BM_Optional<int> m_pointAnim;  // the turn being played
    /* 0x7D4 */ bool m_isPointAnimStarted;
    /* 0x7D5 */ bool m_isAreaHighlighted;
    /* 0x7D8 */ float m_playSpeed;            // of the instrument animations
    /* 0x7DC */ unsigned int m_turnsLeft;     // phrases still to play in the round
    /* 0x7E0 */ int m_streak;                 // phrases in a row played (above 0) or sat out
    /* 0x7E4 */ BM_ComputerPlayer* m_computer;
    /* 0x7E8 */ float m_pressWindow;
    /* 0x7EC */ float m_pressWindowScale;
    /* 0x7F0 */ const char* m_managerName;
    /* 0x7F4 */ bool m_isSquilliam;
    /* 0x7F8 */ int m_numContacts;            // instrument touches in the phrase
    /* 0x7FC */ bool m_isPlaying;             // taking part in the phrase
    /* 0x800 */ int m_playerBit;              // its bit in the notes' masks
    /* 0x804 */ BM_Optional<float> m_contactTimes[BM_NUM_HITS];
    /* 0x81C */ int m_startPos;               // -1 until asked
    /* 0x820 */ Array<BM_TrackEvent*> m_hitNotes;       // hit, not yet gone by
    /* 0x830 */ HeapList<BM_TrackEvent*> m_pendingNotes;  // passed, not yet too old
    /* 0x838 */ float m_botMaxError;
    /* 0x83C */ float m_botMaxErrorBeats;
    /* 0x840 */ Array<Struct_8020F96C*> unk840[2];      // never used, so what they hold is unknown
};

IThink_BM_Player* CreateIThink_BM_Player(GameObject* a_object, IThink_BM_PlayerData* a_data);
void BindBMPlayerLib(gmMachine* a_machine);

#endif
