#ifndef GAME_ITHINK_WS_PLAYER_H
#define GAME_ITHINK_WS_PLAYER_H

#include "game/players/IThinkPlayer.h"
#include "game/minigames/goolagoon/weightandsea/IThink_WS_Lifter.h"
#include "game/minigames/goolagoon/weightandsea/IThink_WS_Manager.h"

// Weight & Sea: The player's think part (IThink_WS_Player.cpp): collects weights, loads them on its
// lifter's bar and stops the boost bar. The IThink_WS_Player script function names are real
// (scripts); the other names and the file name are made up.

class gmMachine;
class gmThread;
class IThink_WS_Player;

class IMoveBiPed;

// What the player's think part is made from
struct IThink_WS_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ const char* m_lifterName;  // the lifter it loads
    /* 0xCC */ const char* m_otherLifterName;
    /* 0xD0 */ const char* m_leftWristBone;
    /* 0xD4 */ const char* m_rightWristBone;
    /* 0xD8 */ const char* m_chestBone;
    /* 0xDC */ float m_grabPoint;  // how far through the grab animation the weight's taken
    /* 0xE0 */ float m_dropPoint;  // the same for dropping it
    /* 0xE4 */ float m_loadPoint;  // and for loading it
};

// The objects the player keeps track of
struct WS_PlayerHandles {
    WS_PlayerHandles() {
        m_manager = 0;
        m_lifter = 0;
        m_otherLifter = 0;
    }
    /* 0x00 */ GameObjectHandle m_manager;
    /* 0x04 */ GameObjectHandle m_lifter;
    /* 0x08 */ GameObjectHandle m_otherLifter;
};

class IThink_WS_Player : public IThinkPlayer {
public:
    // What it's doing (m_state)
    enum State {
        STATE_WALKING,
        STATE_SCRIPTED,
        STATE_GRABBING,
        STATE_DROPPING,
        STATE_LOADING,
        STATE_LIFTING
    };
    enum Animation {
        ANIM_IDLE,
        ANIM_WALK,
        ANIM_RUN,
        ANIM_TURN,
        ANIM_CARRY_IDLE,
        ANIM_HEAVY_CARRY_MOVE,
        ANIM_HEAVY_CARRY_TURN,
        ANIM_MEDIUM_CARRY_MOVE,
        ANIM_MEDIUM_CARRY_TURN,
        ANIM_LIGHT_CARRY_MOVE,
        ANIM_LIGHT_CARRY_TURN,
        ANIM_GRAB,
        ANIM_DROP,
        ANIM_LOAD,
        ANIM_READY,
        ANIM_THROW,
        ANIM_COUNT
    };

    IThink_WS_Player();
    virtual ~IThink_WS_Player();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x801AB764
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();

    // Changes what it's doing
    void ScriptedStateEnable(int a_state);
    // What it does in each state
    void UpdateWalking(float a_dt);
    void UpdateScripted(float a_dt);
    void UpdateGrabbing(float a_dt);
    void UpdateDropping(float a_dt);
    void UpdateLoading(float a_dt);
    void UpdateLifting(float a_dt);
    // The computer's walking
    void UpdateBot(float a_dt);
    // Sets the walking and carrying animations' weights
    void PlayMoveAnims(IMoveBiPed* a_mover, IAnimate* a_anim);
    // Call functions in the object's script
    void CallScript(const char* a_event);
    void CallScript(const char* a_event, GameObject* a_first);
    void CallScript(const char* a_event, GameObject* a_first, int a_number);
    void CallScript(const char* a_event, GameObject* a_first, GameObject* a_second);
    void CallScript(const char* a_event, GameObject* a_first, GameObject* a_second, int a_number);

    /* 0x39C */ int m_state;
    /* 0x3A0 */ WS_PlayerHandles m_handles;
    /* 0x3AC */ const char* m_lifterName;
    /* 0x3B0 */ const char* m_otherLifterName;
    /* 0x3B4 */ const char* m_managerName;
    /* 0x3B8 */ float m_carrySpeed;  // of the usual speed
    /* 0x3BC */ Vector3 m_grabPos;   // where the weight was picked up
    /* 0x3C8 */ int m_weightSize;    // 0 light to 2 heavy (the difficulty shifts it by one)
    /* 0x3CC */ int m_side;          // its end of the bar, 1 or 2 (-1 not known yet)
    /* 0x3D0 */ bool m_isCarrying;
    /* 0x3D1 */ bool m_isInZone;  // at its end of the bar
    /* 0x3D4 */ const char* m_leftWristBone;
    /* 0x3D8 */ const char* m_rightWristBone;
    /* 0x3DC */ const char* m_chestBone;
    /* 0x3E0 */ float m_grabPoint;
    /* 0x3E4 */ float m_dropPoint;
    /* 0x3E8 */ float m_loadPoint;
    /* 0x3EC */ int m_grabStep;
    /* 0x3F0 */ int m_dropStep;
    /* 0x3F4 */ int m_loadStep;
    /* 0x3F8 */ int m_loadSide;
    /* 0x3FC */ int m_liftStep;
    /* 0x400 */ int m_liftSide;
    /* 0x404 */ float m_boostLevel;      // the boost bar, 0 to 1
    /* 0x408 */ float m_boostDirection;  // 1 up, -1 down
    /* 0x40C */ float m_boostStop;       // where it was stopped (-1 not yet)
    /* 0x410 */ int m_boostCount;        // times it's been back down
    /* 0x414 */ float m_botStopLevel;    // where the computer stops it
    /* 0x418 */ float m_fetchTime;       // how long the computer's been on the way
    /* 0x41C */ AnimControllerEntry m_anims[ANIM_COUNT];
};

// Makes the think part of a player's object
IThink_WS_Player* CreateIThink_WS_Player(GameObject* a_object, IThink_WS_PlayerData* a_data);
// Registers the player's script functions
void BindIThinkWSPlayerLib(gmMachine* a_machine);
// Named after their script functions (real); the gmf prefix is made up
int gmfIThink_WS_PlayerScriptedStateEnable(gmThread* a_thread);
int gmfIThink_WS_PlayerGetBoostLevel(gmThread* a_thread);
int gmfIThink_WS_PlayerGetBoostWindow(gmThread* a_thread);
int gmfIThink_WS_PlayerGetBoostCount(gmThread* a_thread);

#endif
