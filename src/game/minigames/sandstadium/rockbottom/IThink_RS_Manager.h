#ifndef GAME_ITHINK_RS_MANAGER_H
#define GAME_ITHINK_RS_MANAGER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/util/SharedString.h"
#include "engine/input/Gamepad.h"
#include "engine/sound/SoundManager.h"
#include "engine/util/ObjectArray.h"
#include "engine/macros.h"

// Rock Bottom: The music game itself (IThink_RS_Manager.cpp): the manager's think part, which reads a
// song and runs the game, and each player's stave of notes on the screen.
// The game calls the tail of a long note its "color bar" and the places notes are tapped "Hit Zones".
// The file name is made up (the original's isn't known). The script parts of the gmf names are real;
// the other names are made up, and the unknown members keep their offset names.

class gmMachine;
class gmThread;
class IThink_RS_Manager;

// The note buttons (B, A, X and Y); no note keeps the third, X
enum { RS_UNUSED_BUTTON = 2, RS_BUTTON_COUNT = 4 };

// An instrument's notes, by difficulty
enum RS_Level { RS_LEVEL_EASY, RS_LEVEL_MEDIUM, RS_LEVEL_HARD, RS_LEVEL_COUNT };

// The sprites a stave has for note heads, and as many for tails
enum { RS_STAVE_SPRITES = 10 };

// RS_Note::m_state
enum RS_NoteState {
    RS_NOTE_COMING,
    RS_NOTE_HELD,    // also once held to its end
    RS_NOTE_PLAYED,  // a tap hit, or a long note let go early
    RS_NOTE_MISSED,
    RS_NOTE_STATE_COUNT
};

// IThink_RS_Manager::m_state
enum RS_GameState {
    RS_GAME_IDLE,
    RS_GAME_STARTING,  // waiting for the music and the instruments to load
    RS_GAME_PLAYING
};

// A section of the song
struct RS_Section {
    /* 0x00 */ float m_startTime;
    /* 0x04 */ float m_endTime;
    /* 0x08 */ float m_beatLength;
};

// An animation a player changes to, and when
struct RS_AnimChange {
    /* 0x00 */ int m_anim;
    /* 0x04 */ float m_time;
};
typedef Array<RS_AnimChange> RS_AnimChanges;

// A note of an instrument
struct RS_Note {
    // When a long note ends
    float GetEndTime() const { return m_startTime + m_length; }

    /* 0x00 */ float m_startTime;
    /* 0x04 */ float m_length;
    /* 0x08 */ unsigned short m_buttons;  // a bit a button
    /* 0x0A */ unsigned short m_state;    // RS_NoteState
    /* 0x0C */ float m_alpha;            // fades out once played or missed
};
typedef Array<RS_Note> RS_Notes;

// A script function to call, and when
struct RS_Event {
    /* 0x00 */ float m_time;
    /* 0x04 */ String m_call;  // its name, then an optional string argument
};

// An instrument: its sound, its notes (easy, medium and hard) and its animations
struct RS_Instrument {
    RS_Instrument() { unk4 = 0; }
    /* 0x00 */ String m_sound;
    /* 0x04 */ int unk4;  // set to 0, never read
    /* 0x08 */ RS_Notes m_notes[RS_LEVEL_COUNT];
    /* 0x38 */ RS_AnimChanges m_anims;
};

// A note tail's color, each part from 0 to 1
struct RS_NoteColor {
    // 0x80198F04
    RS_NoteColor() {}
    /* 0x00 */ float m_red;
    /* 0x04 */ float m_green;
    /* 0x08 */ float m_blue;
    /* 0x0C */ float m_alpha;
};

class TextureWidget;  // a sprite on a screen (TextureWidget.h)

// The smaller of two numbers. Lesser in its place changes the code.
inline float RS_Min(const float& a_first, const float& a_second) {
    return a_first < a_second ? a_first : a_second;
}

// One player's stave of notes on the screen
struct RS_Stave {
    RS_Stave();
    ~RS_Stave();

    // Shows a_notes on the stave widget, from a_time of the song
    void SetUp(IThink_RS_Manager* a_stage, TextureWidget* a_widget, RS_Notes* a_notes, float a_time);
    // Removes its note sprites
    void TakeDown();
    // Moves the song on by a_dt and places the note sprites
    void Scroll(float a_dt);

    /* 0x00 */ float m_direction;  // the side of the button the notes come from: -1 left, 1 right
    /* 0x04 */ float m_time;       // the song's time
    /* 0x08 */ unsigned int m_firstNote;  // the first note still shown
    /* 0x0C */ IThink_RS_Manager* m_stage;
    /* 0x10 */ RS_Notes* m_notes;
    /* 0x14 */ TextureWidget* m_widget;  // the script's "Stave1" to "Stave4"
    /* 0x18 */ bool unk18[RS_BUTTON_COUNT];               // set to false, never read
    /* 0x1C */ String m_buttonTextures[RS_BUTTON_COUNT];  // saved, never read
    // The script's widgets for each button (NULL for the third), its note head and its tail
    /* 0x2C */ TextureWidget* m_buttons[RS_BUTTON_COUNT];
    /* 0x3C */ TextureWidget* m_heads[RS_BUTTON_COUNT];
    /* 0x4C */ TextureWidget* m_tails[RS_BUTTON_COUNT];
    // The sprites that show the notes
    /* 0x5C */ TextureWidget* m_headSprites[RS_STAVE_SPRITES];
    /* 0x84 */ TextureWidget* m_tailSprites[RS_STAVE_SPRITES];
};

// What the manager's object is made from
struct IThink_RS_ManagerData : public ObjectData {
    /* 0x60 */ PartData* m_scriptData;
    /* 0x64 */ const char* m_songPath;  // the song's XML file
    /* 0x68 */ float m_noteCrossTime;   // seconds a note takes to cross a stave
    /* 0x6C */ float m_noteFadeTime;    // seconds a played or missed note takes to fade
    // The tails' alphas by note state
    /* 0x70 */ float m_upcomingAlpha;
    /* 0x74 */ float m_missedAlpha;
    /* 0x78 */ float m_heldAlpha;
    /* 0x7C */ float m_playedAlpha;
    // Curves over the difficulty: how early a press may come, and how far off a release may be
    /* 0x80 */ const char* m_pressAllowanceCurveName;
    /* 0x84 */ const char* m_releaseAllowanceCurveName;
};

// The manager object's think part: the song and the game
class IThink_RS_Manager : public IThink {
public:
    // In CreateIThink_RS_Manager
    IThink_RS_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
        m_state = RS_GAME_IDLE;
        m_isMusicReady = false;
        m_musicInstance = 0;
        m_songTime = 0.0f;
        m_scrollSpeed = 1.0f / 3.0f;
        m_noteFadeTime = 1.0f;
        for (int i = 0; i < ARRAY_SIZE(m_noteColors); i++) {
            m_noteColors[i].m_red = 1.0f;
            m_noteColors[i].m_green = 1.0f;
            m_noteColors[i].m_blue = 1.0f;
            m_noteColors[i].m_alpha = 1.0f;
        }
        m_pressAllowanceCurve = 0;
        m_releaseAllowanceCurve = 0;
        // only set once the music starts
#if AVOID_UB
        m_nextEvent = 0;
#endif
    }
    virtual ~IThink_RS_Manager();
    // Runs the current state
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    // One per state
    virtual void UpdateIdle(float a_dt);
    virtual void UpdateWaiting(float a_dt);
    virtual void UpdatePlaying(float a_dt);

    void ScrollStaves(float a_dt) {
        for (int i = 0; i < ARRAY_SIZE(m_staves); i++) {
            m_staves[i].Scroll(a_dt);
        }
    }
    void SetUp(GameObject* a_object, IThink_RS_ManagerData* a_data);
    // Reads the song's XML file
    void LoadSong(const char* a_path);
    // Starts the music and puts up the players' staves
    void StartPlaying();
    // Stops the game and calls the script's OnFinish
    void End();
    // In seconds, by a player's difficulty (0 to 1)
    float GetPressAllowance(float a_difficulty) const;
    float GetReleaseAllowance(float a_difficulty) const;

    /* 0x28 */ float m_songTime;
    /* 0x2C */ float m_scrollSpeed;   // staves a second
    /* 0x30 */ float m_noteFadeTime;  // seconds a played or missed note takes to fade
    /* 0x34 */ RS_NoteColor m_noteColors[RS_NOTE_STATE_COUNT];
    /* 0x74 */ String m_music;        // the backing track's sound
    /* 0x78 */ bool m_isMusicReady;
    /* 0x7C */ SoundInstance* m_musicInstance;
    /* 0x80 */ Array<RS_Section> m_sections;
    /* 0x90 */ ObjectArray<RS_Instrument> m_instruments;
    /* 0xA0 */ ObjectArray<RS_Event> m_events;  // in time order
    /* 0xB0 */ unsigned int m_nextEvent;
    /* 0xB4 */ RS_Stave m_staves[4];  // one per player's place
    /* 0x364 */ Curve* m_pressAllowanceCurve;
    /* 0x368 */ Curve* m_releaseAllowanceCurve;
    /* 0x36C */ int m_state;  // RS_GameState
};

IThink_RS_Manager* CreateIThink_RS_Manager(GameObject* a_object, IThink_RS_ManagerData* a_data);
// Registers the scripts' functions
void BindRSLib(gmMachine* a_machine);
// Named after their script functions (real); the gmf prefix is made up
int gmfRS_Begin(gmThread* a_thread);
int gmfRS_End(gmThread* a_thread);
int gmfRS_SetWinner(gmThread* a_thread);

// 0x8019AE3C
// Like Curve::GetValue, but the time is clamped to the curve instead of looping
inline float RS_GetCurveValue(const Curve* a_curve, float a_time)
{
    a_time = Clamp(a_time, 0.0f, a_curve->m_length);
    int key = a_curve->FindKey(a_time);
    int nextKey = key + 1;
    float elapsed;
    float span;
    if (nextKey == (int)a_curve->m_keys.m_size) {
        // Between the last key and the first
        nextKey = 0;
        //! @bug: past the last key the value still blends towards the first key, over the wrong span.
        //! Nothing uses this: every curve in the game has keys at 0 and at its length
#if FIX_BUGS
        // It doesn't loop: the first key's value before it, the last key's after it
        return a_curve->m_keys.m_data[a_time < a_curve->GetTime(0) ? 0 : key].m_value;
#else
        if (a_time <= a_curve->GetTime(0)) {
            elapsed = a_time + (a_curve->m_length - a_curve->GetTime(key));
            span = (a_curve->m_length - a_curve->GetTime(key)) + a_curve->GetTime(key);
        } else {
            elapsed = a_time - a_curve->GetTime(key);
            span = (a_curve->m_length - a_curve->GetTime(key)) + a_curve->GetTime(key);
        }
#endif
    } else {
        elapsed = a_time - a_curve->GetTime(key);
        span = a_curve->GetTime(nextKey) - a_curve->GetTime(key);
    }
    if (span == 0.0f) {
        elapsed = 1.0f;
    } else {
        elapsed /= span;
    }
    float value = elapsed * (a_curve->m_keys[nextKey].m_value - a_curve->m_keys.m_data[key].m_value)
                  + a_curve->m_keys.m_data[key].m_value;
    return value;
}

// 0x8019AFA0
inline float IThink_RS_Manager::GetReleaseAllowance(float a_difficulty) const
{
    if (m_releaseAllowanceCurve != 0) {
        return RS_GetCurveValue(m_releaseAllowanceCurve, a_difficulty);
    }
    return 0.2f;
}

// 0x8019AFD4
inline float IThink_RS_Manager::GetPressAllowance(float a_difficulty) const
{
    if (m_pressAllowanceCurve != 0) {
        return RS_GetCurveValue(m_pressAllowanceCurve, a_difficulty);
    }
    return 0.2f;
}

#endif
