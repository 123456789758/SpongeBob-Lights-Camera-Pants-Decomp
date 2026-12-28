#ifndef GAME_ITHINK_BO_POLICEARM_H
#define GAME_ITHINK_BO_POLICEARM_H

#include "engine/objects/GameObject.h"
#include "engine/physics/CollisionMeshData.h"
#include "game/objects/IMoveFly.h"

// Breakin' Out: the police arm's think part (IThink_BO_PoliceArm.cpp).
// The names are made up; unknown things keep their address names.

class IThink_BO_Player;
struct IThink_BO_PoliceArmData;

class IThink_BO_PoliceArm : public IThink {
public:
    enum {
        STATE_IDLE = 1,
        STATE_APPEAR,
        STATE_ALIGN,
        STATE_APPROACH,
        STATE_LIFT,
        STATE_CARRY,
        STATE_DROP,
        STATE_LEAVE,
        STATE_DONE
    };

    IThink_BO_PoliceArm();
    virtual ~IThink_BO_PoliceArm();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    GameObject* GetGameObject() { return IComponent::m_owner; }
    IMoveFly* GetMover() { return static_cast<IMoveFly*>(GetGameObject()->m_move); }

    // Turns both claws to a_angle (one each way), and one of them
    void SetClawAngle(float a_angle);
    void TurnClaw(int a_index, float a_angle);
    GameObject* GetTargetObject();
    IThink_BO_Player* GetTargetPlayer();
    bool SetTarget(const GameObjectHandle& a_player);
    void SetPaused(bool a_isPaused);
    bool HasTarget();
    // Lets go of a target that has gone, and leaves
    void LoseTarget();
    void ReleaseTarget();
    void SetState(int a_state);
    void MoveTarget(const Vector3& a_delta);
    void UpdateAppear(float a_dt);
    Vector3 GetGoal();
    void UpdateApproach(float a_dt);
    void UpdateAlign(float a_dt);
    void UpdateCatch(float a_dt);
    bool TurnToTarget(float a_dt);
    bool MoveToTarget(float a_dt, bool a_isFull);
    void MoveAvoidingWalls(const Vector3& a_delta);
    void EnterLift();
    void UpdateLift();
    void EnterCarry();
    void UpdateCarry(float a_dt);
    void EnterDrop();
    void UpdateDrop(float a_dt);
    void EnterLeave();
    void UpdateLeave(float a_dt);
    void CheckGone();
    void QueueDestroy();

    /* 0x28 */ GameObjectHandle m_target;    // the player
    /* 0x2C */ int m_state;
    /* 0x30 */ bool m_isNewState;
    /* 0x31 */ bool m_hasDropped;            // the player is in the containment pen
    /* 0x32 */ bool m_hasCaught;
    /* 0x34 */ float m_distanceLeft;         // the least distance it has had left
    /* 0x38 */ float m_angleLeft;            // the least angle it has had left
    /* 0x3C */ Vector3 m_offset;             // from the goal, in its own frame
    /* 0x48 */ float m_descended;
    /* 0x4C */ float m_appearDelay;
    /* 0x50 */ float m_descendSpeed;
    /* 0x54 */ float m_leaveSpeed;
    /* 0x58 */ float m_dropSpeed;
    /* 0x5C */ float unk5C;  // loaded from the level, never read
    /* 0x60 */ float m_liftSpeed;
    /* 0x64 */ float m_carrySpeed;
    /* 0x68 */ float m_acceleration;         // its mover's, put back when it leaves
    /* 0x6C */ float m_carryHeight;
    /* 0x70 */ Vector3 m_velocity;
    /* 0x7C */ float m_waitTime;
    /* 0x80 */ bool m_dontCatch;             // the player is out of the light
    /* 0x81 */ bool m_isPaused;              // by BOLightSetScriptedState
    /* 0x84 */ int m_pausedFlags;            // the MOVE_STATE_ flags kept while paused
    /* 0x88 */ GameObjectHandle m_hookAttach;      // the child object the player hangs from
    /* 0x8C */ float m_clawAngle;
    /* 0x90 */ GameObjectHandle m_claws[2];
    /* 0x98 */ Array<Plane> m_walls;         // the watch light's walls
    /* 0xA8 */ Vector3 m_dropPoint;
    /* 0xB4 */ bool m_hasDropPoint;
};

IThink_BO_PoliceArm* CreateIThink_BO_PoliceArm(GameObject* a_owner, IThink_BO_PoliceArmData* a_data);

#endif
