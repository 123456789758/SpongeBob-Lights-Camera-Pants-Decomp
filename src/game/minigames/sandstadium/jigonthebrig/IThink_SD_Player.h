#ifndef GAME_ITHINK_SD_PLAYER_H
#define GAME_ITHINK_SD_PLAYER_H

// Jig on the Brig: A dancer's think part (IThink_SD_Player.cpp).
// The file name is made up (the original's isn't known), and so are the names.

#include "game/minigames/sandstadium/jigonthebrig/IThink_SD_Manager.h"

// The buttons to press: the arrows (the pad's or the stick's directions), then four face buttons
enum {
    SD_BUTTON_UP,
    SD_BUTTON_DOWN,
    SD_BUTTON_LEFT,
    SD_BUTTON_RIGHT,
    SD_BUTTON_FIRST_FACE,
    SD_NUM_BUTTON_KINDS = 8
};

// The game action of the first SD_BUTTON_, the others follow in order. Only the face buttons' are
// read (A, B, X and Y): the arrows come from the stick's axes
enum { SD_ACTION_FIRST = 0x6E };

// How a button went (the script's a_action)
enum { SD_RESULT_NONE, SD_RESULT_CORRECT, SD_RESULT_WRONG, SD_RESULT_EARLY, SD_RESULT_LATE };

// What a dancer is doing
enum {
    SD_DANCER_SCRIPTED,  // its mover follows its script
    SD_DANCER_IDLE,
    SD_DANCER_PRESS,
    SD_DANCER_DANCE
};

// The steps of a dance
enum { SD_STEP_TURN, SD_STEP_DANCE, SD_STEP_TURN_BACK };

// How a dance turns the dancer first, named after the events in its animation
enum {
    SD_TURN_NONE = -1,
    SD_TURN_CLOCKWISE,
    SD_TURN_ANTICLOCKWISE,
    SD_TURN_CENTER,
    SD_TURN_OPPOSITE,
    SD_NUM_TURNS
};

// A dancer's animations: idle, the dances (small 1 to 4, medium 5 to 8, large 9 to 12), and failing
enum {
    SD_ANIM_IDLE,
    SD_ANIM_FIRST_DANCE,
    SD_ANIM_LAST_DANCE = 12,
    SD_ANIM_WRONG,
    SD_ANIM_MISSED,
    SD_NUM_ANIMS
};

// What a dancer's think part is made from
struct SD_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ int m_place;
};

// One button of a set
struct SD_Button {
    /* 0x00 */ int m_result;  // SD_RESULT_
    /* 0x04 */ bool m_isOpen;  // within its time
    /* 0x08 */ int m_button;  // SD_BUTTON_
    /* 0x0C */ int m_icon;
};

// The buttons of the set a dancer is pressing
struct SD_ButtonSet {
    SD_Button& GetButton(unsigned int a_index) { return m_buttons.m_data[a_index]; }

    /* 0x00 */ int m_result;      // correct until a button fails, then that failure
    /* 0x04 */ int m_openButton;  // the button whose time it is
    /* 0x08 */ int m_nextResult;  // the button the next result goes to
    /* 0x0C */ Array<SD_Button> m_buttons;
};

// A dancer: presses the set's buttons, dances and keeps its score
class IThink_SD_Player : public IThinkPlayer {
public:
    IThink_SD_Player() {
        m_score = 0;
        m_move = 0;
        m_lastMove = -1;
        m_isDebugDance = false;
        m_numDebugDances = 0;
        m_set.m_result = SD_RESULT_NONE;
        m_set.m_openButton = 0;
        m_isStickHeld = false;
        // the factory's SetState reads m_state before anything sets it
#if AVOID_UB || FIX_BUGS
        m_state = SD_DANCER_IDLE;
#endif
    }
    virtual ~IThink_SD_Player();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x8025A144
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = SD_NUM_ANIMS;
        return m_anims;
    }
    virtual void NameAnimations();
    virtual void OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event);

    AnimControllerEntry& GetAnim(int a_index) { return m_anims[a_index]; }
    void SetState(int a_state);
    void UpdateScripted();
    void UpdateIdle();
    void UpdatePresses();
    void UpdateDance(float a_dt);
    // The SD_BUTTON_ pressed this frame (-1 if none)
    int ReadButton();
    // Scores the set and dances the move, or the "Wrong" or "Missed" animation
    void StartDance(int a_move);
    // Records the next button's result
    void RecordResult(int a_result);
    void StartSet();
    // The current button's time starts, ends, and (for a computer player) comes to be pressed
    void OpenButton(int a_button);
    void CloseButton();
    void PressForComputer(int a_button);
    void AddButton(int a_icon);
    void AddToScore(int a_points, bool a_notify);

    /* 0x39C */ int m_state;           // SD_DANCER_
    /* 0x3A0 */ float m_turnElapsed;
    /* 0x3A4 */ int m_danceStep;       // SD_STEP_
    /* 0x3A8 */ int m_move;            // the dance's animation
    /* 0x3AC */ int m_turnKind;        // SD_TURN_
    /* 0x3B0 */ float m_turnedAngle;
    /* 0x3B4 */ SD_ButtonSet m_set;
    /* 0x3D0 */ int m_computerResult;  // how a computer player does this set
    /* 0x3D4 */ int m_score;
    /* 0x3D8 */ const char* m_managerName;
    /* 0x3DC */ GameObjectHandle m_manager;
    /* 0x3E0 */ int m_place;
    /* 0x3E4 */ int m_lastMove;        // the last dance picked for a set done right
    /* 0x3E8 */ bool m_isStickHeld;
    /* 0x3E9 */ bool m_isDebugDance;   // only numbered moves set it (leftover)
    /* 0x3EC */ int m_numDebugDances;  // read only with JIG_TEST_DANCE
    /* 0x3F0 */ AnimControllerEntry m_anims[SD_NUM_ANIMS];
};

void BindSDPlayerLib(gmMachine* a_machine);
IThink_SD_Player* CreateIThink_SD_Player(GameObject* a_object, ObjectData* a_data);

#endif
