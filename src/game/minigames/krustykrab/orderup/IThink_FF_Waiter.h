#ifndef GAME_ITHINK_FF_WAITER_H
#define GAME_ITHINK_FF_WAITER_H

// Order Up: The waiter: takes orders at the tables, enters them at the counter with a button combo,
// and carries the trays from the counter to the tables (IThink_FF_Waiter.cpp).
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

#include "engine/macros.h"
#include "engine/EngineTypes.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/GameObject.h"
#include "engine/util/SharedString.h"
#include "game/players/IThinkPlayer.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/krustykrab/orderup/FFCommon.h"
#include "game/minigames/krustykrab/orderup/IThink_FF_Manager.h"

class gmThread;
class gmMachine;

// The waiter's object data
struct IThink_FF_WaiterData {
    /* 0x00 */ IThinkPlayerData m_player;
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ float unkC8;                 // only copied to unk3D0
    /* 0xCC */ const char* m_spotNames[4];  // the counter, then the three tables
    /* 0xDC */ float m_traySpacing;
    /* 0xE0 */ int m_comboLength;
    /* 0xE4 */ float m_pressDelay;  // a computer player's, between buttons
    /* 0xE8 */ const char* m_trayBone;
    /* 0xEC */ float m_trayRotationX;  // degrees, as the next two
    /* 0xF0 */ float m_trayRotationY;
    /* 0xF4 */ float m_trayRotationZ;
    /* 0xF8 */ float m_trayOffsetX;
    /* 0xFC */ float m_trayOffsetY;
    /* 0x100 */ float m_trayOffsetZ;
    /* 0x104 */ float m_moveDuration;
    /* 0x108 */ float m_moveEase;
    /* 0x10C */ float m_moveStretch;
};

class IThink_FF_Waiter : public IThinkPlayer {
public:
    // m_state
    enum State {
        STATE_IDLE,
        STATE_SCRIPTED_MOVE,  // to the start spot, for the scripts
        STATE_WAIT_FOR_MANAGER,
        STATE_MOVE,
        STATE_GIVE_TRAY,
        STATE_GET_DIRTY_TRAY,  // leftover: nothing enters it
        STATE_GET_FOOD_TRAY,
        STATE_ENTER_ORDER,  // the button combo, at the counter
        STATE_TAKE_ORDER
    };

    // m_spot: 1 to 3 are the tables
    enum {
        SPOT_COUNTER = 0,
        SPOT_START = 1,
        SPOT_COUNT = 4
    };

    enum Anim {
        ANIM_IDLE,
        ANIM_TRAY_IDLE,
        ANIM_TRAY_THROW,
        ANIM_TRAY_COLLECT,
        ANIM_TRAY_DELIVER,
        ANIM_TRAY_RETURN,
        ANIM_ORDER_ADD,
        ANIM_ORDER_COLLECT,
        ANIM_ORDER_TAKE,
        ANIM_ORDER_TAKE_IDLE,
        ANIM_COUNT
    };

    enum { MAX_COMBO = 10 };

    IThink_FF_Waiter() {
        m_state = STATE_WAIT_FOR_MANAGER;
        m_pendingState = STATE_IDLE;
        m_trays = new FF_TrayStack;
        m_spot = SPOT_START;
        m_isStickHeld = false;
        m_order = 0;
        m_targetSpot = -1;
        m_mustWalkToStart = false;
        ClearPresses();
        // m_step isn't set until a state sets it
#if AVOID_UB
        m_step = 0;
#endif
    }
    // 0x8016A708
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual ~IThink_FF_Waiter();
    virtual bool Activate();
    virtual void Release();
    virtual void Update(float a_dt);
    virtual void NameAnimations();

    void StepIdle(float a_dt);
    void StepComputerPlayer();
    void StepScriptedMove(float a_dt);
    void StepMove(float a_dt);
    void StepGiveTray(float a_dt);
    void StepGetDirtyTray(float a_dt);
    void StepGetFoodTray(float a_dt);
    void StepEnterOrder(float a_dt);
    void StepTakeOrder(float a_dt);
    // The action button at a spot: starts whatever can be done there
    void UseSpot(int a_spot);
    void MoveToNextSpot(bool a_left);
    void ClearPresses();
    bool IsComboRight();
    // Makes up random buttons for the order
    void MakeCombo();
    // 1 to 3, as the scripts number the buttons (-1 for another)
    int GetButtonNumber(int a_button);
    // NULL if its object is gone
    IThink_FF_Manager* GetManager();

    // EnterState unguarded; ChangeState only notes the state while still waiting for the manager
    void EnterState(int a_state);
    void ChangeState(int a_state);
    // Stops the mover and sets the object upright
    void StandUp(IMove* a_mover);

    /* 0x39C */ int m_state;
    /* 0x3A0 */ float m_pressDelay;
    /* 0x3A4 */ float m_errorRate;  // the chance a computer player gets the first button wrong
    /* 0x3A8 */ float m_pressTime;
    /* 0x3AC */ int m_targetSpot;  // where a computer player is heading (-1 none)
    /* 0x3B0 */ FF_Place* m_spots[SPOT_COUNT];
    /* 0x3C0 */ float m_moveDuration;
    /* 0x3C4 */ float m_moveEase;
    /* 0x3C8 */ float m_moveStretch;
    /* 0x3CC */ int m_previousSpot;
    /* 0x3D0 */ float unk3D0;           // loaded from the level, never read
    /* 0x3D4 */ FF_TrayStack* m_trays;  // what it carries
    /* 0x3D8 */ const char* m_trayBone;
    /* 0x3DC */ int m_pendingState;
    /* 0x3E0 */ const char* m_managerName;
    /* 0x3E4 */ GameObjectHandle m_manager;
    /* 0x3E8 */ int m_table;  // the table it's serving
    /* 0x3EC */ int m_step;   // progress within the state
    /* 0x3F0 */ RenderMatrix m_trayOffset;
    /* 0x430 */ int m_spot;
    /* 0x434 */ bool m_isStickHeld;
    /* 0x438 */ int m_combo[MAX_COMBO];    // the buttons for the order
    /* 0x460 */ int m_pressed[MAX_COMBO];  // the buttons pressed
    /* 0x488 */ int m_pressCount;
    /* 0x48C */ int m_comboLength;
    /* 0x490 */ FF_Order* m_order;  // taken but not yet on the list
    /* 0x494 */ bool m_mustWalkToStart;
    /* 0x498 */ AnimControllerEntry m_anims[ANIM_COUNT];
};

IThink* CreateIThink_FF_Waiter(GameObject* a_object, IThink_FF_WaiterData* a_data);
void BindFFWaiterLib(gmMachine* a_machine);

#endif
