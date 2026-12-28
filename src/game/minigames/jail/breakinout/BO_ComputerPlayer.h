#ifndef GAME_BO_COMPUTERPLAYER_H
#define GAME_BO_COMPUTERPLAYER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"

// Breakin' Out: the computer player (BO_ComputerPlayer.cpp).
// The names are made up.

class IThink_BO_Player;
struct CollisionObject;

// One of its yes-or-no choices, made again every so often
struct BO_ComputerChoice {
    BO_ComputerChoice();

    /* 0x00 */ float m_lastActTime;
    /* 0x04 */ int m_half;    // which half of its period it was in
    /* 0x08 */ bool m_isOn;
};

struct BO_ComputerPlayer {
    enum { STATE_NONE, STATE_COLLECT, STATE_RELEASE };
    enum { DODGE_NONE, DODGE_LIGHT, DODGE_PLAYER };
    enum { BUTTON_COLLECT = 1, BUTTON_RELEASE = 2, BUTTON_DASH = 4 };
    enum { CHOICE_AVOID, CHOICE_SPRINGPAD, CHOICE_ROPE, CHOICE_LIT, CHOICE_ESCAPE, CHOICE_COUNT };

    BO_ComputerPlayer();
    virtual ~BO_ComputerPlayer();

    void FindOpponents();
    void Update(float a_dt);
    GameObject* GetPlayerObject() const;
    IThink_BO_Player* GetPlayer() const;
    // For its mover: how fast, and which way
    float GetSpeed();
    const Vector3* GetMoveDirection();
    // Tell all the computer players
    static void TellAllWindUp();
    static void TellAllInmateReady();
    void OnWindUp();
    void OnInmateReady();
    void OnCollected();
    void OnKnocked();
    bool CanWalk() const;
    bool HasJustGivenWay() const;
    float GetTimeSinceGiveWay() const;
    void GiveWay(BO_ComputerPlayer* a_other);
    void KeepApart();
    void Think(float a_dt);
    void PickStartState();
    void UpdateRelease(float a_dt);
    void UpdateCollect(float a_dt);
    bool IsAtRope(GameObject* a_rope);
    void GoToSpringpad(GameObject* a_springpad);
    void GoTo(const Vector3& a_target);
    void PressCollect();
    void PressRelease();
    void DashAt(GameObject* a_target);
    bool CanDash() const;
    const Vector3* GetPosition() const;
    void OnLightChange(bool a_isLit);
    void DodgeLitLights(float a_dt);
    void Dodge(float a_dt);
    bool DodgeLight(const GameObject* a_light, bool a_isOtherWay);
    void AvoidPlayers();
    void DashAtPlayer(const GameObjectHandle* a_target);
    void KeepDodgeInside();
    float GetRadius();
    GameObjectHandle PickRope(float* a_best);
    float GetFractionAlongX() const;
    bool StartCollecting();
    void SetState(int a_state);
    void Delay(float a_time);
    bool MakesMistake();
    bool GetsItRight();
    bool FlipBySkill(float a_bias, bool a_value);
    float GetSkill();
    bool UpdateChoice(float a_dt, float a_period, float a_offTime, float a_bias, int a_choice);
    void Init(const GameObjectHandle* a_player);

    /* 0x04 */ int m_state;
    /* 0x08 */ int m_dodge;               // what it's dodging
    /* 0x0C */ float m_nextLightCheck;
    /* 0x10 */ float m_nextPick;          // when it next picks where to go
    /* 0x14 */ float m_lightDistance;
    /* 0x18 */ float m_time;
    /* 0x1C */ float m_thinkTime;         // when it next thinks
    /* 0x20 */ float m_giveWayTime;
    /* 0x24 */ float m_stateTime;
    /* 0x28 */ float m_dashHeld;
    /* 0x2C */ float m_lastDash;
    /* 0x30 */ float m_dodgeClock;        // picks the side it dodges to
    /* 0x34 */ Vector3 m_move;            // the way it wants to go
    /* 0x40 */ Vector3 m_smoothedMove;
    /* 0x4C */ Vector3 m_dodgeMove;
    /* 0x58 */ Vector3 m_toLight;         // the way to the light it's in
    /* 0x64 */ GameObjectHandle m_springpad;
    /* 0x68 */ GameObjectHandle m_rope;
    /* 0x6C */ GameObjectHandle m_dashTarget;
    /* 0x70 */ bool m_wasDashing;
    /* 0x74 */ int m_buttons;             // the ones it holds this frame
    /* 0x78 */ unsigned int m_maxCarry;
    /* 0x7C */ BO_ComputerChoice m_choices[CHOICE_COUNT];
    /* 0xB8 */ GameObjectHandle m_player;
    /* 0xBC */ Array<GameObjectHandle> m_opponents;
};

class IMoveBiPed;
// Where the object will be in a_time (also used by Loot Scootin')
Vector3 PredictObjectPosition(float a_time, GameObject* a_object, IMoveBiPed* a_mover);

#endif
