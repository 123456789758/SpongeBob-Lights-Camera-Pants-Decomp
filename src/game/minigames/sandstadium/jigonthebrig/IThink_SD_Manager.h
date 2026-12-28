#ifndef GAME_ITHINK_SD_MANAGER_H
#define GAME_ITHINK_SD_MANAGER_H

#include "engine/util/ValueArray.h"
#include "engine/objects/parts/IPfx.h"
#include "game/players/IThinkPlayer.h"
#include "game/system/CallScriptFunction.h"
#include "game/minigames/bonus/motherofpearl/IThink_MOP_Player.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "game/system/ScriptParams.h"

// Jig on the Brig: Squilliam's think part, the manager (IThink_SD_Manager.cpp), and helpers that call
// the objects' scripts.
// The file name is made up (the original's isn't known). The SD_ function names are real
// (scripts), the rest made up.

class gmMachine;
class SoundInstance;
class Widget;
class IThink_SD_Player;

// The four dancers' places (start positions); each has a stave, on the screen's left or right
enum { SD_NUM_PLACES = 4 };
enum { SD_NUM_ICONS = 20 };

// What the manager is doing
enum {
    SD_MANAGER_WAIT,  // for the music
    SD_MANAGER_RUN
};

// The manager's animations
enum { SD_MANAGER_ANIM_IDLE, SD_MANAGER_ANIM_DISPLAY, SD_MANAGER_ANIM_POINT, SD_MANAGER_ANIM_BASH,
       SD_MANAGER_NUM_ANIMS };

// 0x80257084, 0x802572F0, 0x802596A8
template <class A>
inline void SD_CallScript(const GameObject* a_object, const char* a_name, const A& a_value) {
    if (BeginScriptCall(a_object, a_name)) {
        AddScriptParam(a_value);
        gmCallScript::End();
    }
}

// 0x80257568, 0x80259914, 0x80259BD4, 0x80259E84
template <class A, class B>
inline void SD_CallScript(const GameObject* a_object, const char* a_name, const A& a_first,
                          const B& a_second) {
    if (BeginScriptCall(a_object, a_name)) {
        AddScriptParam(a_first);
        AddScriptParam(a_second);
        gmCallScript::End();
    }
}

// The ends of a stave, which the scrolling icons move along
struct SD_Stave {
    SD_Stave();
    /* 0x00 */ FlatVector m_start;
    /* 0x08 */ FlatVector m_end;
};

// The dancer in a place
struct SD_Dancer {
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ float m_difficulty;
    /* 0x08 */ bool m_isComputer;  // a computer player
};

// An event of the dance file, or of a set's timeline
struct SD_Event {
    SD_Event() {
        m_time = 0.0f;
        m_name = "";
        m_args = "";
        m_button = -1;
        m_move = -1;
        m_icon = -1;
    }
    /* 0x00 */ float m_time;
    /* 0x04 */ String m_name;
    /* 0x08 */ String m_args;
    /* 0x0C */ int m_button;  // SD_BUTTON_
    /* 0x10 */ int m_move;    // the dance's animation
    /* 0x14 */ int m_icon;
};

// A scrolling icon
struct SD_Icon {
    /* 0x00 */ bool m_isUsed;
    /* 0x01 */ bool m_isScrolling;
    /* 0x04 */ Widget* m_widget;
    /* 0x08 */ float m_startTime;
    /* 0x0C */ int m_place;  // whose stave it's on
};

// A combo length and the bonus it gives
struct SD_ComboBonus {
    /* 0x00 */ int m_count;
    /* 0x04 */ int m_points;
};

// What the manager's think part is made from
struct SD_ManagerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_danceFile;
    /* 0xC8 */ const char* m_iconName;  // the icon widgets' names, less their numbers
    /* 0xCC */ SD_Stave m_staves[SD_NUM_PLACES];
    /* 0x10C */ int m_smallPoints;  // the points for a small, medium and large dance
    /* 0x110 */ int m_mediumPoints;
    /* 0x114 */ int m_largePoints;
    /* 0x118 */ SD_ComboBonus m_comboBonuses[2];
    /* 0x128 */ float m_turnTime;  // the time a dancer takes to turn
    /* 0x12C */ float m_pressTolerance;
    /* 0x130 */ float m_signalFraction;
};

// The manager: reads the dance file and runs it, scrolls the icons and counts the combos
class IThink_SD_Manager : public IThinkPlayer {
public:
    IThink_SD_Manager();
    virtual ~IThink_SD_Manager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x802578B4
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = SD_MANAGER_NUM_ANIMS;
        return m_anims;
    }
    virtual void NameAnimations();
    virtual void OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event);

    void ReadDanceFile();
    void SetState(int a_state);
    // Waits for the music
    void UpdateWait();
    // Runs the dance file's events and the set's timeline
    void UpdateRun(float a_dt);
    // Takes a place for a dancer, if it's free
    void AddDancer(const GameObjectHandle& a_handle, int a_place, bool a_isComputer,
                   float a_difficulty);
    // Adds an event to the timeline, keeping it in order of time
    void AddTimelineEvent(SD_Event a_event);
    // Makes the timeline of the set whose "Display" event is at a_index
    void BuildTimeline(unsigned int a_index);
    // NULL if the place has no dancer
    IThink_SD_Player* GetDancer(int a_place);
    static void MusicCallback(SoundInstance* a_sound, void* a_data, int a_event);
    // The name of an icon's widget
    const char* GetIconName(int a_icon);
    void FindIconWidgets();
    // Takes a free icon for a place's stave (-1 if none)
    int TakeIcon(int a_place, float a_time);
    void CallOnStartIconScroll(int a_icon);
    void UpdateIcons();
    void HideIcons();
    // Counts a dance towards a player's combo; returns its points and gives any combo bonus
    int CountMove(int a_place, bool a_isHit, int* a_bonus);

    /* 0x39C */ int m_state;  // SD_MANAGER_
    /* 0x3A0 */ SD_Dancer m_dancers[SD_NUM_PLACES];
    /* 0x3D0 */ const char* m_danceFile;
    /* 0x3D4 */ float m_turnTime;
    /* 0x3D8 */ String m_musicName;  // from the dance file
    /* 0x3DC */ bool m_isMusicReady;
    /* 0x3E0 */ SoundInstance* m_music;
    /* 0x3E4 */ ValueArray<SD_Event> m_events;  // the dance file's
    /* 0x3F4 */ unsigned int m_nextEvent;
    /* 0x3F8 */ float m_time;
    /* 0x3FC */ int m_lastMove;                   // the last dance picked
    /* 0x400 */ bool m_isSetRunning;
    /* 0x404 */ ValueArray<SD_Event> m_timeline;  // the set's
    /* 0x414 */ unsigned int m_nextTimelineEvent;
    /* 0x418 */ Array<int> m_buttons;             // the set's, in order
    /* 0x428 */ Array<int> m_dancerIcons[SD_NUM_PLACES];
    /* 0x468 */ float m_notificationTime;         // from an icon's appearing to its button's time
    /* 0x46C */ float m_buttonTime;               // between buttons
    /* 0x470 */ int m_numButtons;                 // in a set
    /* 0x474 */ float m_pressTolerance;           // how far off a press may be, in seconds
    /* 0x478 */ float m_signalFraction;           // of the way to the first press: the set starts
    /* 0x47C */ const char* m_iconName;
    /* 0x480 */ SD_Stave m_staves[SD_NUM_PLACES];
    /* 0x4C0 */ SD_Icon m_icons[SD_NUM_ICONS];
    /* 0x600 */ int m_smallPoints;
    /* 0x604 */ int m_mediumPoints;
    /* 0x608 */ int m_largePoints;
    /* 0x60C */ int m_movePoints;                 // the current dance's
    /* 0x610 */ int m_combos[SD_NUM_PLACES];
    /* 0x620 */ SD_ComboBonus m_comboBonuses[2];
    /* 0x630 */ AnimControllerEntry m_anims[SD_MANAGER_NUM_ANIMS];
    /* 0x6F0 */ int m_anim;                       // SD_MANAGER_ANIM_
};

IThink_SD_Manager* CreateIThink_SD_Manager(GameObject* a_object, ObjectData* a_data);
// A random dance from a_min to a_max, other than a_avoid
int SD_PickMove(int a_min, int a_max, int a_avoid);
void BindSDManagerLib(gmMachine* a_machine);

#endif
