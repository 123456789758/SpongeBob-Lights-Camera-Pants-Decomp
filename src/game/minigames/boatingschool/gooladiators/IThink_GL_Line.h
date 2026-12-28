#ifndef GAME_ITHINK_GL_LINE_H
#define GAME_ITHINK_GL_LINE_H

#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IMove.h"
#include "engine/sound/SoundManager.h"
#include "engine/util/SharedString.h"

// Goo-ladiators: the hook on its line. It comes down for a rider or a pinball and takes it away,
// bringing a rider back to where it started.
// The file name is made up (the original's isn't known). The names are made up; unknown things
// keep their address names.

class gmMachine;
class IThink_GL_Player;
class GLPlayer;
class IRender;
struct GLLineData;

class IMoveFly;

class IMovePhysics;

enum GL_LineState {
    GL_LINE_DONE = 1,
    GL_LINE_WAITING,
    GL_LINE_REACHING,  // going to its target
    GL_LINE_LIFTING,   // hooking it and going up
    GL_LINE_CARRYING,  // over to where the rider started
    GL_LINE_LOWERING,
    GL_LINE_LEAVING
};

class IThink_GL_Line : public IThink {
public:
    IThink_GL_Line();
    virtual ~IThink_GL_Line();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void OnPause();
    virtual void Release();
    virtual void Deactivate();

    // Where the hook takes hold of a rider: its hook bone. a_isRelative takes off the tip's offset.
    Vector3 GetHoldPosition(bool a_isRelative) const;
    Vector3 GetHookTipOffset() const;
    GLPlayer* GetTargetRider() const;
    GameObject* GetTarget() const;
    IThink_GL_Player* GetTargetRiderPart();
    IThink_GL_Player* FindTargetRiderPart();
    bool HasRider() const { return GetTargetRider() != 0; }
    // Also starts the wait before coming down
    void SetTarget(const GameObjectHandle* a_target);
    // a_state is a GL_LineState
    void SetState(int a_state);
    // Moves the target (which hangs from the hook) by a_delta
    void MoveTarget(const Vector3* a_delta);
    void StepWaiting(float a_dt);
    void StepReaching();
    void StepReachingRider();
    void EnterLifting();
    void StepLifting();
    void EnterCarrying();
    void StepCarrying();
    void EnterLowering();
    void StepLowering();
    void EnterLeaving();
    void StepLeaving();
    // Where the hook goes to pick up its target
    Vector3 GetGrabPoint() const;
    // Once it can't be seen (or has stopped)
    void FinishWhenOutOfSight();
    // Destroys it, and its target if that isn't a rider
    void QueueDestroy();
    void StopSound();
    GameObject* GetOwnerObject() const { return IComponent::m_owner; }

    /* 0x28 */ GameObjectHandle m_hookTip;  // the hook object's child
    /* 0x2C */ GameObjectHandle m_target;
    /* 0x30 */ String unk30;                // set to empty, never read
    /* 0x34 */ bool unk34;   // set to false, never read
    /* 0x38 */ int m_state;  // GL_LineState
    /* 0x3C */ bool m_isStateNew;
    /* 0x40 */ Vector3 m_carryOffset;  // from the grab point to the hook
    /* 0x4C */ float m_waitTime;
    /* 0x50 */ float m_reachSpeed;
    /* 0x54 */ float m_leaveSpeed;
    /* 0x58 */ float m_lowerSpeed;
    /* 0x5C */ float m_lowerAcceleration;
    /* 0x60 */ float m_liftSpeed;
    /* 0x64 */ float m_carrySpeed;
    /* 0x68 */ float m_leaveAcceleration;
    /* 0x6C */ float m_carryHeight;
    /* 0x70 */ float m_minLeaveHeight;  // below this it counts as seen while leaving
    /* 0x74 */ float m_waitElapsed;
    /* 0x78 */ const char* m_upSound;
    /* 0x7C */ const char* m_downSound;
    /* 0x80 */ SoundInstance* m_sound;
};

// Registers nothing
void BindGLLineLib(gmMachine* a_machine);

// The pre-draw callback of the hook's render part: draws the line down to the view plane
void GL_DrawLineBeam(IRender* a_render);
IThink_GL_Line* CreateIThink_GL_Line(GameObject* a_object, GLLineData* a_data);

#endif
