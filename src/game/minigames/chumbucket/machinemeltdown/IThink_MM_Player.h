#ifndef GAME_ITHINK_MM_PLAYER_H
#define GAME_ITHINK_MM_PLAYER_H

#include "engine/objects/parts/IMoveBiPed.h"
#include "game/players/IThinkPlayer.h"

// Machine Meltdown: the think part of the player, who walks about, steered by a pad or by
// itself, and repairs machines, and its script functions (IThink_MM_Player.cpp).
// The file name is made up (the original's isn't known). The names after gmf are real (scripts),
// the rest made up; unknown things keep their address names.

class gmThread;
class gmMachine;
class IAnimate;

// The game actions that repair: any face button
enum {
    MM_ACTION_REPAIR_X = 0x3C,  // X
    MM_ACTION_REPAIR_Y = 0x3D,  // Y
    MM_ACTION_REPAIR_A = 0x3E,  // A
    MM_ACTION_REPAIR_B = 0x3F   // B
};

struct IThink_MM_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ float m_maxDistance;  // how far from the other player it goes
};

struct IThink_MM_PlayerSettings {
    IThink_MM_PlayerSettings() {
        m_managerName = 0;
        m_manager = 0;
        m_maxDistance = 4.0f;
    }

    /* 0x00 */ const char* m_managerName;
    /* 0x04 */ GameObjectHandle m_manager;
    /* 0x08 */ float m_maxDistance;
};

// The repair set up by the trigger the player is in
struct IThink_MM_PlayerRepair {
    IThink_MM_PlayerRepair() {
        m_standPoint = 0;
        m_target = 0;
        m_anim = 0;
        m_step = 0;
        m_animEventFactor = 0.5f;
        m_timeLeft = 0.0f;
        m_repairType = 0;
        m_animIndex = 0;
        m_animRepeatCount = 1;
        m_location[0] = 0;
        m_gestureStep = 0;
        m_nextX = 0.0f;
        m_nextY = 1.0f;
    }

    // Named after the script's StandPoint, RepairTarget, RepairAnimIndex, RepairAnimEventFactor,
    // RepairType and AnimRepeatCount (not m_anim, m_step and m_timeLeft)
    /* 0x00 */ GameObjectHandle m_standPoint;  // where the player stands, and faces its way
    /* 0x04 */ GameObjectHandle m_target;      // the machine
    /* 0x08 */ AnimControllerEntry* m_anim;
    /* 0x0C */ int m_step;               // IThink_MM_Player::RepairStep
    /* 0x10 */ float m_animEventFactor;  // how far into the animation OnRepairAnimEvent comes
    /* 0x14 */ float m_timeLeft;         // of repairing, unless the gesture is made again
    /* 0x18 */ int m_repairType;         // IThink_MM_Player::RepairType
    /* 0x1C */ int m_animIndex;          // 1 for Repair1
    /* 0x20 */ int m_animRepeatCount;    // times through the animation that one gesture is good for
    /* 0x24 */ char m_location[0x40];  // the trigger's name
    /* 0x64 */ int m_gestureStep;      // how much of the circle or flick has been made
    /* 0x68 */ float m_nextX;          // the stick direction the circle needs next
    /* 0x6C */ float m_nextY;
};

// What the computer player is after
struct IThink_MM_PlayerGoal {
    IThink_MM_PlayerGoal() {
        m_trigger = 0;
        m_readyMachine = 0;
        m_targetMachine = 0;
        m_reactionTime = 0.0f;
    }

    /* 0x00 */ GameObjectHandle m_trigger;        // the one it heads for
    /* 0x04 */ GameObjectHandle m_readyMachine;   // reached, to be repaired
    /* 0x08 */ GameObjectHandle m_targetMachine;  // being walked to
    /* 0x0C */ float m_reactionTime;              // waited before making the gesture
};

class IThink_MM_Player : public IThinkPlayer {
public:
    enum State { STATE_WALKING, STATE_SCRIPTED, STATE_REPAIRING };
    // STARTING: OnRepairStart is still to call. PLAYING: waiting for the animation event.
    enum RepairStep { REPAIR_NONE, REPAIR_STARTING, REPAIR_PLAYING, REPAIR_EVENT_SENT };
    // The gesture: a face button, a circle of the right stick, or a flick of it down and up. Every
    // trigger in the level asks for the button, so twirl and pump (named after their icons in the
    // trigger script) are leftovers.
    enum RepairType { REPAIR_TYPE_NONE, REPAIR_TYPE_BUTTON, REPAIR_TYPE_TWIRL, REPAIR_TYPE_PUMP };
    // The repair animations are Repair1 to Repair11 (no trigger asks for the last)
    enum Anim { ANIM_IDLE, ANIM_WALK, ANIM_RUN, ANIM_TURN, ANIM_REPAIR1, ANIM_COUNT = 15 };
    // The difficulty curves, named after their files (repairlevel, repair_start, repair_end and
    // repair_rate)
    enum CurveIndex {
        CURVE_REPAIR_LEVEL,  // how good a repair is (given to OnRepair)
        CURVE_REPAIR_START,  // the computer repairs a machine below this efficiency
        CURVE_REPAIR_END,    // and keeps on until it reaches this
        CURVE_REPAIR_RATE    // and waits 1 minus this before a gesture
    };

    IThink_MM_Player() {
        m_state = STATE_WALKING;
        m_velocity.x = 0.0f;
        m_velocity.y = 0.0f;
        m_velocity.z = 0.0f;
    }
    virtual ~IThink_MM_Player();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    // 0x80125654
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();

    void StepWalking(float a_dt);
    void BlendWalkAnimations(IMoveBiPed* a_mover, IAnimate* a_anim);
    void StepRepairing(float a_dt);
    // Whether the pad's gesture has been made (or the computer's delay is over)
    bool CheckRepairGesture(float a_dt);
    // Calls the machine's OnRepair script function
    void CallOnRepair(GameObject* a_self, GameObject* a_target, float a_strength);
    // Calls a function of the player's own script, with the repair animation's number
    void CallRepairEvent(GameObject* a_self, const char* a_name);
    void StepScripted();
    void UpdateComputerPlayer(float a_dt);

    void SetState(int a_state) {
        if (m_state != a_state) {
            switch (m_state) {
            case STATE_SCRIPTED: {
                IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
                mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
                mover->SetTopSpeed(0.0f);
                mover->SetFlags(0);
                break;
            }
            case STATE_REPAIRING:
                m_repair.m_step = REPAIR_NONE;
                break;
            }
            switch (a_state) {
            case STATE_SCRIPTED: {
                IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
                mover->SetScriptFlags(MOVE_OPT_UNSCALED);
                mover->SetTopSpeed(m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f);
                mover->SetFlags(0);
                break;
            }
            case STATE_REPAIRING:
                m_repair.m_step = REPAIR_STARTING;
                break;
            }
            m_state = a_state;
        }
    }
    void ClearRepair() {
        m_repair.m_standPoint = 0;
        m_repair.m_target = 0;
        m_repair.m_anim = 0;
        m_repair.m_step = REPAIR_NONE;
        m_repair.m_animEventFactor = 0.5f;
        m_repair.m_repairType = REPAIR_TYPE_NONE;
        m_repair.m_animIndex = 0;
        m_repair.m_gestureStep = 0;
        m_repair.m_nextX = 0.0f;
        m_repair.m_nextY = 1.0f;
        m_goal.m_reactionTime = 0.0f;
    }

    /* 0x39C */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x66C */ IThink_MM_PlayerSettings m_settings;
    /* 0x678 */ Vector3 m_startPos;  // the player is drawn back to its z
    /* 0x684 */ int m_state;         // State
    /* 0x688 */ Vector3 m_velocity;  // measured from how far it moved
    /* 0x694 */ Vector3 m_lastPos;
    /* 0x6A0 */ IThink_MM_PlayerRepair m_repair;
    /* 0x710 */ IThink_MM_PlayerGoal m_goal;
};

IThink_MM_Player* CreateIThink_MM_Player(GameObject* a_object, ObjectData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfMM_Player_SetScriptedState(gmThread* a_thread);
int gmfMM_Player_SetRepairTarget(gmThread* a_thread);
int gmfMM_Player_ClearRepairTarget(gmThread* a_thread);
int gmfMM_Player_SetRepairLocation(gmThread* a_thread);
int gmfMM_Player_GetManagerObject(gmThread* a_thread);

// Registers the script functions above
void BindMMPlayerLib(gmMachine* a_machine);

#endif
