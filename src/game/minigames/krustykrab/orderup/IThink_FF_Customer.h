#ifndef GAME_ITHINK_FF_CUSTOMER_H
#define GAME_ITHINK_FF_CUSTOMER_H

// Order Up: The customer: walks to a free table, sits, waits to order and for the food, eats it and
// leaves (IThink_FF_Customer.cpp).
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions; the other names are made up; unknown things keep their address names.

#include "engine/macros.h"
#include "game/players/IThinkPlayer.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/krustykrab/orderup/FFCommon.h"

class gmThread;
class gmMachine;
class IMoveBiPed;
class WaypointGraph;
class FF_Tray;
class IThink_FF_Manager;

// The customer's object data
struct IThink_FF_CustomerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ const char* m_seatNames[FF_TABLE_COUNT];
    /* 0xD4 */ const char* m_exitWaypointName;
    /* 0xD8 */ int unkD8;           // only copied to unk3AC (an empty string)
    /* 0xDC */ float m_sleepyTime;  // waiting this long makes it doze off
};

class IThink_FF_Customer : public IThinkPlayer {
public:
    // m_state
    enum State {
        STATE_IDLE,
        STATE_SCRIPTED,
        STATE_WAIT_FOR_MANAGER,
        STATE_WALK_IN,
        STATE_WAIT,  // seated
        STATE_EAT,
        STATE_WALK_OUT
    };

    // A sleepy animation comes right after its waiting one
    enum Anim {
        ANIM_IDLE,
        ANIM_WALK,
        ANIM_SIT,
        ANIM_ORDER,
        ANIM_WAIT_ORDER,
        ANIM_WAIT_ORDER_SLEEPY,
        ANIM_WAIT_FOOD,
        ANIM_WAIT_FOOD_SLEEPY,
        ANIM_NO,
        ANIM_EATING,
        ANIM_STAND,
        ANIM_COUNT
    };

    IThink_FF_Customer();
    virtual ~IThink_FF_Customer();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x80175A20
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();

    void SetUpFromData(IThink_FF_CustomerData* a_data);
    // Unless a_force, the state is only noted while still waiting for the manager
    void ScriptStateEnable(int a_state, bool a_force);
    void StepIdle();
    void StepScripted();
    void StepWalkIn(float a_dt);
    void StepWait(float a_dt);
    void StepEat(float a_dt);
    void StepWalkOut(float a_dt);
    // To a table (a_in) or to the exit
    void StartWalking(bool a_in);
    // Walks the waypoints; true at the end
    bool FollowWaypoints(float a_dt);
    void StartEating(FF_Tray* a_tray);
    // The waiter has taken its order
    void TakeOrder();
    // It shakes its head at a wrong tray
    void RefuseTray();
    // Sits it at a free table (false if there's none)
    bool ForceSeated();
    // Blends between the idle and walking animations by speed
    void BlendWalk(IMoveBiPed* a_mover, IAnimate* a_animate);
    IThink_FF_Manager* GetManager();

    /* 0x39C */ int m_state;
    /* 0x3A0 */ FF_Place* m_seats[FF_TABLE_COUNT];
    /* 0x3AC */ int unk3AC;   // loaded from the level, never read
    /* 0x3B0 */ int m_pendingState;
    /* 0x3B4 */ int m_stateBeforeScript;
    /* 0x3B8 */ const char* m_managerName;
    /* 0x3BC */ GameObjectHandle m_manager;
    /* 0x3C0 */ int m_table;  // -1 until it has one
    /* 0x3C4 */ int m_step;   // progress within the state
    /* 0x3C8 */ int m_waitAnim;
    /* 0x3CC */ int m_waypoint;
    /* 0x3D0 */ bool m_isWalkingIn;
    /* 0x3D4 */ float m_eatingTime;  // for the whole meal (FF_Customer_SetEatingTime)
    /* 0x3D8 */ float m_eatingTimer;
    /* 0x3DC */ bool m_isOrderTaken;
    /* 0x3E0 */ FF_Tray* m_tray;
    /* 0x3E4 */ int m_itemCount;
    /* 0x3E8 */ int m_itemsEaten;
    /* 0x3EC */ const char* m_exitWaypointName;
    /* 0x3F0 */ float m_sleepyTime;
    /* 0x3F4 */ float m_waitTimer;
    /* 0x3F8 */ AnimControllerEntry m_anims[ANIM_COUNT];
};

// Named after their script functions (real); the gmf prefix is made up
int gmfFF_Customer_ScriptStateEnable(gmThread* a_thread);
int gmfFF_Customer_GetManagerName(gmThread* a_thread);
int gmfFF_Customer_SetEatingTime(gmThread* a_thread);
int gmfFF_Customer_StartMove(gmThread* a_thread);
int gmfFF_Customer_ForceSeated(gmThread* a_thread);

IThink_FF_Customer* CreateIThink_FF_Customer(GameObject* a_object, ObjectData* a_data);
void BindFFCustomerLib(gmMachine* a_machine);

#endif
