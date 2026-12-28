#ifndef GAME_ITHINK_CHARGE_PLAYER_H
#define GAME_ITHINK_CHARGE_PLAYER_H

#include "engine/EngineTypes.h"
#include "game/players/IThinkPlayer.h"

// Charge!: the think part of the player, who fills up at a charger and discharges at the
// checkpoints (on screen: Recharge Bays and Spinners), and its script functions
// (IThink_Charge_Player.cpp).
// The file name is made up (the original's isn't known). The names after gmf are real (scripts),
// the rest made up; unknown things keep their address names.

class gmThread;
class gmMachine;
class Gamepad;
class IMoveBiPed;
class IAnimate;

// The game action it reads
enum { CHARGE_ACTION_USE = 0x12 };  // A: uses a checkpoint; held, fills up at a charger

// The player model's pre-draw callback; does nothing
void Charge_PreDrawPlayer(IRender* a_part);

struct IThink_Charge_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_checkpointPrefix;  // the checkpoints' names are this and a number
    /* 0xC8 */ int m_checkpointCount;
    /* 0xCC */ const char* m_chargerPrefix;
    /* 0xD0 */ int m_chargerCount;
    /* 0xD4 */ float m_useDistance;  // how near a checkpoint must be to use it
    /* 0xD8 */ const char* m_turntableName;
    /* 0xDC */ float m_checkpointWait;  // how long the computer leaves a used checkpoint alone
};

// A charger or checkpoint the player is using, and how far it's got
struct IThink_Charge_PlayerTarget {
    IThink_Charge_PlayerTarget() : m_step(0) { m_object = 0; }

    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ int m_step;
};

struct IThink_Charge_PlayerChargers {
    /* 0x00 */ const char* m_prefix;  // the chargers' names are this and a number
    /* 0x04 */ int m_count;
    /* 0x08 */ Array<GameObjectHandle> m_objects;
};

// The player: a state machine that steers its object with its animations and holds a charge that
// leaks away
class IThink_Charge_Player : public IThinkPlayer {
public:
    enum State { STATE_IDLE, STATE_SCRIPTED, STATE_CHARGING, STATE_DISCHARGING };
    enum ChargeStep { CHARGE_WAITING, CHARGE_FILLING };
    enum DischargeStep {
        DISCHARGE_DONE = -1,
        DISCHARGE_START,
        DISCHARGE_TURN,
        DISCHARGE_ATTACK,
        DISCHARGE_FINISH
    };
    enum Anim {
        ANIM_IDLE,
        ANIM_WALK,
        ANIM_RUN,
        ANIM_TURN,
        ANIM_ATTACK,
        ANIM_GENERATE,
        ANIM_ZAPPED,
        ANIM_BIG_ZAPPED,
        ANIM_COUNT
    };
    // The difficulty curves, named after their files (charge_peddlerate, leakage, botspeed and
    // like_for_opp_tagged_wp); curve 0 isn't used here
    enum CurveIndex {
        CURVE_CHARGE_RATE = 1,
        CURVE_LEAKAGE,
        CURVE_BOT_SPEED,
        CURVE_LIKE_OPPONENT_TAGGED
    };

    IThink_Charge_Player() : m_generateTimeLeft(0.0f), m_useDistance(1.0f) {
        m_state = STATE_IDLE;
        m_charge = 0.0f;
        m_isWalkingToTarget = false;
        m_turntable = 0;
    }
    virtual ~IThink_Charge_Player();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    // 0x800E3830
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();

    void ChargeUp(float a_dt) {
        m_charge += a_dt * GetCurveValue(CURVE_CHARGE_RATE, false, m_difficulty);
        if (m_charge > 1.0f) {
            m_charge = 1.0f;
        }
    }
    void SetState(int a_state);
    void StepIdle(float a_dt);
    void StepScripted();
    void StepCharging(float a_dt);
    void StepDischarging();
    void UpdateComputerPlayer(float a_dt);
    // Calls the charger's OnCharge script function
    void CallOnCharge(GameObject* a_charger, GameObject* a_player);
    void BlendWalkAnimations(IMoveBiPed* a_mover, IAnimate* a_anim);
    // Calls OnInteract of the nearest checkpoint in reach, if it has any charge
    void UseNearestCheckpoint();
    void PushOffCheckpoints();

    /* 0x39C */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x51C */ float m_charge;  // 0 to 1
    /* 0x520 */ int m_state;     // State
    /* 0x524 */ IThink_Charge_PlayerTarget m_charger;  // the step is a ChargeStep
    /* 0x52C */ float m_generateTimeLeft;  // counted down while filling; never read
    /* 0x530 */ bool m_buttonPressed;      // to start filling
    /* 0x534 */ IThink_Charge_PlayerTarget m_checkpointTarget;  // the step is a DischargeStep
    /* 0x53C */ float m_useDistance;
    /* 0x540 */ Array<GameObjectHandle> m_checkpoints;
    /* 0x550 */ Array<float> m_checkpointWaits;  // one for each of m_checkpoints
    /* 0x560 */ float m_checkpointWait;
    /* 0x564 */ int m_checkpointCount;
    /* 0x568 */ const char* m_checkpointPrefix;
    /* 0x56C */ const char* m_turntableName;
    /* 0x570 */ GameObjectHandle m_turntable;
    /* 0x574 */ IThink_Charge_PlayerChargers m_chargers;
    /* 0x58C */ float unk58C;              // set to 0, never read
    /* 0x590 */ bool m_isWalkingToTarget;  // the computer player's
};

IThink_Charge_Player* CreateIThink_Charge_Player(GameObject* a_object, IThink_Charge_PlayerData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfCharge_SetChargerObject(gmThread* a_thread);
int gmfCharge_ModifyCharge(gmThread* a_thread);
int gmfCharge_GetCharge(gmThread* a_thread);
int gmfCharge_StartDischarge(gmThread* a_thread);
int gmfCharge_RemoveCheckpoint(gmThread* a_thread);
int gmfCharge_SetScriptedState(gmThread* a_thread);
// Registers the script functions above
void BindChargePlayerLib(gmMachine* a_machine);

#endif
