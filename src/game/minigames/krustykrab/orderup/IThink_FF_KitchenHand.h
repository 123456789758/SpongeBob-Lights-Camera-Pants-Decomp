#ifndef GAME_ITHINK_FF_KITCHENHAND_H
#define GAME_ITHINK_FF_KITCHENHAND_H

// Order Up: The cook (the scripts' kitchen hand): walks along three food benches and the counter,
// puts burgers, fries and drinks on a tray and serves it (IThink_FF_KitchenHand.cpp).
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions; the other names are made up; unknown things keep their address names.

#include "engine/macros.h"
#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/physics/Transform.h"
#include "engine/objects/parts/IMove.h"
#include "game/players/IThinkPlayer.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/krustykrab/orderup/FFCommon.h"

class gmMachine;
class gmThread;
class IThink_FF_Manager;
class FF_Tray;
struct FF_Order;

// The work at one food bench
struct FF_Bench {
    /* 0x00 */ float m_workTime;      // how long the food takes
    /* 0x04 */ float m_progressTime;  // how much of that is done
    /* 0x08 */ bool m_isWorking;      // the button is down and OnStartInteract was sent
    /* 0x0C */ GameObject* m_food;
};

// The cook's object data
struct IThink_FF_KitchenHandData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ float unkC8;                  // only copied to unk3D8
    /* 0xCC */ const char* m_placeNames[4];  // drinks, burgers, fries, counter
    /* 0xDC */ const char* m_burgerTemplate;
    /* 0xE0 */ const char* m_friesTemplate;
    /* 0xE4 */ const char* m_drinkTemplate;
    /* 0xE8 */ float m_burgerTime;
    /* 0xEC */ float m_drinkTime;
    /* 0xF0 */ float m_friesTime;
    /* 0xF4 */ float unkF4;  // only copied to unk3A0
    /* 0xF8 */ const char* m_trayBone;
    /* 0xFC */ float m_trayRotationX;  // degrees, as the next two
    /* 0x100 */ float m_trayRotationY;
    /* 0x104 */ float m_trayRotationZ;
    /* 0x108 */ float m_trayOffsetX;
    /* 0x10C */ float m_trayOffsetY;
    /* 0x110 */ float m_trayOffsetZ;
    /* 0x114 */ float m_foodOffsetX;
    /* 0x118 */ float m_foodOffsetY;
    /* 0x11C */ float m_foodOffsetZ;
    /* 0x120 */ const char* m_foodBone;
    /* 0x124 */ float m_moveDuration;
    /* 0x128 */ float m_moveEase;
    /* 0x12C */ float m_moveStretch;
    /* 0x130 */ float m_collectDelay;  // the wait after food is put on the tray
};

class IThink_FF_KitchenHand : public IThinkPlayer {
public:
    // m_state
    enum State {
        STATE_IDLE,
        STATE_SCRIPTED_MOVE,  // to the start place, for the scripts
        STATE_MOVE,
        STATE_DRINKS,
        STATE_BURGERS,
        STATE_FRIES,
        STATE_SERVE_TRAY,
        STATE_PICKUP_TRAY,
        STATE_WAIT_FOR_MANAGER
    };

    // m_place
    enum Place {
        PLACE_DRINKS,
        PLACE_BURGERS,
        PLACE_FRIES,
        PLACE_COUNTER,
        PLACE_COUNT
    };

    enum Anim {
        ANIM_IDLE,
        ANIM_TRAY_IDLE,
        ANIM_TRAY_THROW,
        ANIM_TRAY_PICKUP,
        ANIM_TRAY_SERVE,
        ANIM_BURGER_START,
        ANIM_BURGER_IDLE,
        ANIM_BURGER_ACTION,
        ANIM_BURGER_END,
        ANIM_FRIES_START,
        ANIM_FRIES_IDLE,
        ANIM_FRIES_ACTION,
        ANIM_FRIES_END,
        ANIM_DRINK_START,
        ANIM_DRINK_IDLE,
        ANIM_DRINK_ACTION,
        ANIM_DRINK_END,
        ANIM_COUNT
    };

    IThink_FF_KitchenHand() {
        m_state = STATE_WAIT_FOR_MANAGER;
        m_pendingState = STATE_IDLE;
        m_tray = 0;
        m_place = PLACE_FRIES;
        m_isStickHeld = false;
        m_order = 0;
        m_stateAfterPickup = STATE_BURGERS;
        m_collectDelay = 0.5f;
        m_collectTime = 0.0f;
        m_mustWalkToStart = false;
        // m_step isn't set until a state sets it
#if AVOID_UB
        m_step = 0;
#endif
    }
    // 0x80161B74
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual ~IThink_FF_KitchenHand();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void NameAnimations();

    // Waits for the manager's object and joins it
    void StepWaitForManager();
    // Unless a_now, the state is only noted while still waiting for the manager
    void ScriptStateEnable(int a_state, bool a_now);
    void StartBench(int a_food, FF_Bench* a_bench);
    void StepIdle();
    void StepComputerPlayer();
    void StepScriptedMove(float a_dt);
    void StepMove(float a_dt);
    void StepDrinkBench(float a_dt);
    void StepBurgerBench(float a_dt);
    void StepFriesBench(float a_dt);
    void StepServeTray();
    void StepPickupTray();
    // The action button at a place: work at the bench or serve at the counter
    void UsePlace(int a_place);
    void MoveToNextPlace(bool a_back);
    // Calls the script's OnStartInteract, OnEndInteract or OnCancelInteract
    void CallInteractEvent(const char* a_what, int a_food);
    void ReportProgress(float a_progress);
    // NULL until it has been found
    IThink_FF_Manager* GetManager();

    /* 0x39C */ int m_state;
    /* 0x3A0 */ float unk3A0;       // loaded from the level, never read
    /* 0x3A4 */ float m_errorRate;  // the chance a computer player gets the order wrong
    /* 0x3A8 */ float unk3A8;       // set to 0, never read
    /* 0x3AC */ FF_Order* m_order;  // a computer player's copy of the order it fills
    /* 0x3B0 */ int m_targetPlace;  // -1 or the counter; never read
    /* 0x3B4 */ FF_Place* m_places[PLACE_COUNT];
    /* 0x3C4 */ float m_moveDuration;
    /* 0x3C8 */ float m_moveEase;
    /* 0x3CC */ float m_moveStretch;
    /* 0x3D0 */ int m_previousPlace;
    /* 0x3D4 */ FF_Tray* m_tray;
    /* 0x3D8 */ float unk3D8;       // loaded from the level, never read
    /* 0x3DC */ const char* m_burgerTemplate;
    /* 0x3E0 */ const char* m_friesTemplate;
    /* 0x3E4 */ const char* m_drinkTemplate;
    /* 0x3E8 */ const char* m_trayBone;
    /* 0x3F0 */ RenderMatrix m_trayOffset;
    /* 0x430 */ Vector3 m_foodOffset;
    /* 0x43C */ const char* m_foodBone;
    /* 0x440 */ int m_pendingState;
    /* 0x444 */ const char* m_managerName;
    /* 0x448 */ GameObjectHandle m_manager;
    /* 0x44C */ int m_step;  // progress within the state
    /* 0x450 */ int m_place;
    /* 0x454 */ bool m_isStickHeld;
    /* 0x458 */ FF_Bench m_burgerBench;
    /* 0x468 */ FF_Bench m_drinkBench;
    /* 0x478 */ FF_Bench m_friesBench;
    /* 0x488 */ int m_stateAfterPickup;
    /* 0x48C */ float m_collectDelay;
    /* 0x490 */ float m_collectTime;
    /* 0x494 */ float m_shownProgress;  // the progress last sent to the script
    /* 0x498 */ bool m_mustWalkToStart;
    /* 0x49C */ AnimControllerEntry m_anims[ANIM_COUNT];
};

IThink_FF_KitchenHand* CreateIThink_FF_KitchenHand(GameObject* a_object, IThink_FF_KitchenHandData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfFF_KitchenHand_ScriptStateEnable(gmThread* a_thread);
int gmfFF_KitchenHand_GetManagerName(gmThread* a_thread);

void BindFFKitchenHandLib(gmMachine* a_machine);

#endif
