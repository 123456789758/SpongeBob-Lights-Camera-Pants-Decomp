#ifndef GAME_GL_COMPUTERPLAYER_H
#define GAME_GL_COMPUTERPLAYER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"

// Goo-ladiators: the computer player. It keeps its rider off the edge, goes around pinballs, fetches
// power-ups (leftover, never made) and goes after other riders with its goo.
// The file name is made up (the original's isn't known). The names are made up; unknown things
// keep their address names.

class IThink_GL_Manager;
class IThink_GL_Player;
struct IThink_GL_PlayerSkill;
struct GLManagerData;

// A choice made again every half period
struct GL_PeriodicChoice {
    GL_PeriodicChoice();

    /* 0x00 */ float m_lastOnTime;
    /* 0x04 */ int m_half;  // which half of the period it was made in
    /* 0x08 */ bool m_isOn;
};

enum GL_ComputerState {
    GL_COMPUTER_WANDER,
    GL_COMPUTER_ESCAPE,  // away from the edge
    GL_COMPUTER_AVOID,   // around what's in the way
    GL_COMPUTER_CHASE,
    GL_COMPUTER_FETCH,  // a power-up
    GL_COMPUTER_NONE    // not started
};

// The turn made while wandering
enum GL_TurnKind {
    GL_TURN_NONE,
    GL_TURN_WANDER,    // a random turn
    GL_TURN_AWAY,      // away from the edge
    GL_TURN_STRAIGHT   // straight on after turning away
};

class GL_ComputerPlayer {
public:
    GL_ComputerPlayer();
    virtual ~GL_ComputerPlayer();

    void StopTurn();
    // GL_PredictPosition() for its rider
    Vector3 PredictPosition(float a_time, float a_brakeShare);
    void Start();
    // a_state is a GL_ComputerState
    void SetState(int a_state);
    GL_ComputerState GetState() const { return m_state; }
    // One time in five or so
    void MaybeCharge();
    // Keeps a_target (if not NULL) to go after later
    void RememberTarget(const GameObjectHandle* a_target);
    void Update(float a_dt);
    // Whether it's about to go over the edge
    bool MustEscape();
    // Whether a pinball is in the way (kept in m_obstacle)
    bool IsBlocked();
    void ChooseState();
    bool IsTargetNearEdge(float a_margin);
    GameObject* GetTarget() const;
    // Called when its goo is back: whether to go on with the same target
    void ReconsiderTarget();
    void StepChase(float a_dt);
    // Whether a_offset is ahead along a_direction, within a_maxDistance and a_width of the line
    bool IsAhead(const Vector3* a_direction, const Vector3* a_offset, float a_maxDistance, float a_width);
    void StepAvoid(float a_dt);
    void StepEscape(float a_dt);
    void StepWander(float a_dt);
    // Heads for m_goal; a_rate is not used
    void GoToGoal(float a_rate, float a_dt);
    bool IsEscapingOrAvoiding();
    // Slowed after a hit, and stopped now and then
    void SetWantedVelocity(const Vector3* a_velocity);
    // At most a whole turn a second
    void TurnToward(float a_dt, const Vector3* a_direction);
    // While wandering, goes for the nearest power-up
    void LookForItem();
    // Sets the goal at a_target, leading it if it's a rider
    void AimAt(GameObject* a_target);
    void SetGoal(const Vector3* a_point);
    // Time until it fires again (a_delay is not used)
    float GetFireDelay(float a_delay);
    void LookForTarget(float a_dt);
    bool IsValidTarget(GameObjectHandle a_target);
    // How far its goo gets (1 if it has no launcher)
    float GetGooReach();
    void StepFetch(float a_dt);
    void DecideToBrake(float a_dt);
    float GetDistanceFromCentre(const Vector3* a_position);
    IThink_GL_Manager* GetManager() const;
    // Whether a push on its rider still counts
    bool IsPushed();
    GameObjectHandle GetHandle();
    IThink_GL_Player* GetRiderPart() const;
    GameObject* GetPlayerObject() const;
    float GetAcceleration();
    // On the floor
    Vector3 GetPosition() const;
    Vector3* GetVelocity() const;
    IThink_GL_PlayerSkill* GetSettings() const;
    // How long it goes after a target
    float GetChaseTime();
    // Goes after a rider that's after it
    bool TargetPursuer();
    // How long without a new target before it takes a far one
    float GetItemDelay() const;
    // How near a target has to be before that
    float GetItemRange();
    float GetEdgeMargin() const;
    // 0 to 1
    float GetSkillLevel();
    // Choice a_choice, made every a_period; on again a_timeout after it was last on. a_dt is not used.
    bool ChoosePeriodically(int a_choice, float a_dt, float a_period, float a_timeout, float a_chance);
    bool FailsRoll(float a_chance);
    // A roll against its skill, or a_chance if that's more
    bool PassesRoll(float a_chance);
    // False stays false; true stays true if a roll passes
    bool FilterBySkill(bool a_want, float a_chance);
    void SetOwnerHandle(const GameObjectHandle* a_owner);

    // Turns by a_angle from the way it faces; a_kind is a GL_TurnKind
    void StartTurn(float a_duration, float a_angle, int a_kind);
    void StepTurn(float a_dt);

    /* 0x04 */ GL_ComputerState m_state;
    /* 0x08 */ bool m_wantsToThrow;  // tap: starts a charge, or fires the one going
    /* 0x09 */ bool m_wantsToBrake;
    /* 0x0A */ bool m_wantsToCharge;
    /* 0x0C */ Vector3 m_wantedVelocity;
    /* 0x18 */ int m_turnBalance;  // turns one way less turns the other
    /* 0x1C */ Vector3 m_heading;
    /* 0x28 */ float m_aimOffset;
    /* 0x2C */ Vector3 m_goal;
    /* 0x38 */ GameObjectHandle m_target;
    /* 0x3C */ GameObjectHandle m_rememberedTarget;
    /* 0x40 */ float m_pauseDelay;  // until it may pause again
    /* 0x44 */ float m_pauseLeft;
    /* 0x48 */ float m_pauseLength;
    /* 0x4C */ float m_searchTime;  // since it last reconsidered
    /* 0x50 */ float m_lastChangeTime;
    /* 0x54 */ float m_chaseTime;
    /* 0x58 */ float unk58;         // only counted down, never set above 0
    /* 0x5C */ GameObjectHandle unk5C;  // cleared, never read
    /* 0x60 */ float m_turnStartAngle;
    /* 0x64 */ float m_turnTime;
    /* 0x68 */ float m_turnDuration;
    /* 0x6C */ float m_turnAngle;
    /* 0x70 */ int m_turnKind;  // GL_TurnKind
    /* 0x74 */ float m_time;
    /* 0x78 */ float m_stateTime;
    /* 0x7C */ float m_avoidTime;
    /* 0x80 */ int m_avoidSide;  // which way round; 0 not chosen, 2 the other way from 1
    /* 0x84 */ GameObjectHandle m_obstacle;
    /* 0x88 */ GL_PeriodicChoice m_choices[1];
    /* 0x94 */ GameObjectHandle m_object;
};

// Takes the arena's centre and radius from the manager's data
void GL_SetArena(GLManagerData* a_data);
// Where a rider will be in a_time, less a_brakeShare of time x acceleration and the drag
Vector3 GL_PredictPosition(GameObject* a_object, float a_time, float a_brakeShare);
// Whether a computer player other than a_self already has a_target
bool GL_IsTargetClaimed(const IThink_GL_Manager* a_manager, GameObjectHandle a_target, GL_ComputerPlayer* a_self);

#endif
