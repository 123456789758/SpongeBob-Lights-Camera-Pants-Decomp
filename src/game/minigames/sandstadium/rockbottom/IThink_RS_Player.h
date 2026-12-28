#ifndef GAME_ITHINK_RS_PLAYER_H
#define GAME_ITHINK_RS_PLAYER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/sound/SoundManager.h"
#include "game/players/IThinkPlayer.h"
#include "engine/macros.h"

// Rock Bottom: The player's think part (IThink_RS_Player.cpp): it plays the player's instrument from
// the buttons, or by itself (a computer player).
// The file name is made up (the original's isn't known). The names are made up; unknown members keep
// their offset names.

class IThink_RS_Manager;
struct RS_Instrument;
struct RS_Note;
struct RS_AnimChange;

// The first of the game actions of the four note buttons
enum { RS_FIRST_NOTE_ACTION = 0x5C };  // B, then A, X and Y

// IThink_RS_Player::m_state
enum RS_PlayerState {
    RS_PLAYER_IDLE,
    RS_PLAYER_READY,  // the instrument is loading or loaded
    RS_PLAYER_PLAYING
};

// The animations: idle, then the ones the song picks by number, then these two
enum RS_Anim {
    RS_ANIM_IDLE = 0,
    RS_ANIM_WIN = 31,
    RS_ANIM_LOSE,
    RS_ANIM_COUNT
};

// IThink_RS_Player::m_botState
enum RS_BotState {
    RS_BOT_PICK,  // picks its next note
    RS_BOT_WAIT,  // waits to press it
    RS_BOT_HOLD,  // holds the buttons it chose
    RS_BOT_DONE   // no notes left
};

// What the script's OnButtonPress is told
enum RS_PressResult {
    RS_PRESS_RIGHT,
    RS_PRESS_WRONG,
    RS_PRESS_NONE,          // nothing was pressed for the note
    RS_PRESS_NO_NOTE = 4    // a press with no note near
};

// What the script's OnButtonRelease is told
enum RS_ReleaseResult {
    RS_RELEASE_RIGHT,
    RS_RELEASE_EARLY,
    RS_RELEASE_LATE
};

// The player think part's own settings
struct IThink_RS_PlayerSetup {
    /* 0x00 */ int m_instrument;  // which of the song's instruments
    /* 0x04 */ float unk4;        // only copied to unk9E4
    // Curves over the difficulty: the computer player's timing error (seconds) and accuracy (0 to 1)
    /* 0x08 */ const char* m_timingCurveName;
    /* 0x0C */ const char* m_accuracyCurveName;
    /* 0x10 */ float m_blendInTime;
};

// What the player think part is made from
struct IThink_RS_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ IThink_RS_PlayerSetup m_setup;
};

// The music game's player think part
class IThink_RS_Player : public IThinkPlayer {
public:
    IThink_RS_Player();
    virtual ~IThink_RS_Player();
    // Sets the animation's weights and updates the effects
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Deactivate();
    // 0x8019B008
    virtual float GetBlendInTime() {
        return m_blendInTime;
    }
    // 0x8019B010
    virtual float GetBlendOutTime() {
        return 0.2f;
    }
    // 0x8019B018
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ARRAY_SIZE(m_anims);
        return m_anims;
    }
    // Names the animations
    virtual void NameAnimations();

    // Reads its settings
    void ReadSetup(IThink_RS_PlayerSetup* a_setup);
    // Gets ready to play a_stage's song: picks its notes and loads the instrument's sound
    void GetReady(IThink_RS_Manager* a_stage);
    void StartPlaying();
    void StopPlaying();
    void PlayAnim(unsigned int a_anim);
    void PlayIdle();
    // Silences the instrument until a note is hit
    void Mute(float a_unused);
    // The buttons the computer player holds
    unsigned int GetBotButtons();
    // Plays the song on by one frame
    void Play();

    /* 0x39C */ AnimControllerEntry m_anims[RS_ANIM_COUNT];
    /* 0x9CC */ int m_state;                      // RS_PlayerState
    /* 0x9D0 */ unsigned int m_anim;              // the animation playing (RS_Anim)
    /* 0x9D4 */ unsigned int m_nextAnimChange;
    /* 0x9D8 */ int unk9D8;  // set to 0, never read
    /* 0x9DC */ int m_instrumentIndex;
    /* 0x9E0 */ int m_posID;                      // the stave it has (from 1)
    /* 0x9E4 */ float unk9E4;                     // loaded from the level, never read
    /* 0x9E8 */ float m_volume;                   // the instrument's volume
    /* 0x9EC */ SoundInstance* m_sound;           // the instrument's track
    /* 0x9F0 */ IThink_RS_Manager* m_stage;
    /* 0x9F4 */ RS_Instrument* m_instrument;
    /* 0x9F8 */ Array<RS_Note>* m_notes;          // for its difficulty
    /* 0x9FC */ Array<RS_AnimChange>* m_animChanges;
    /* 0xA00 */ bool m_isHolding;                 // holding a long note
    /* 0xA01 */ bool m_isSoundReady;
    /* 0xA02 */ bool m_isMuted;
    /* 0xA04 */ unsigned int m_buttons;           // the buttons held, a bit each
    /* 0xA08 */ unsigned int m_nextNote;          // the next to judge
    /* 0xA0C */ unsigned int m_notePresses;       // the buttons pressed for it
    /* 0xA10 */ float m_pressAllowance;           // how long before a note its buttons can be pressed
    /* 0xA14 */ float m_releaseAllowance;         // how far from its end a long note can be let go
    /* 0xA18 */ int m_botState;                   // RS_BotState
    /* 0xA1C */ float m_botTime;                  // when the computer player acts next
    /* 0xA20 */ unsigned int m_botNote;           // its next note
    /* 0xA24 */ unsigned int m_botButtons;        // the buttons it last chose
    /* 0xA28 */ float m_botTimingError;           // seconds
    /* 0xA2C */ float m_botAccuracy;              // 0 to 1
    /* 0xA30 */ Curve* m_botTimingCurve;
    /* 0xA34 */ Curve* m_botAccuracyCurve;
    /* 0xA38 */ float m_blendInTime;
};

// Makes a player think part for a_object from its settings
IThink_RS_Player* CreateIThink_RS_Player(GameObject* a_object, IThink_RS_PlayerSetup* a_setup);

#endif
