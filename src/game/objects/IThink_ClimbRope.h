#ifndef GAME_ITHINK_CLIMBROPE_H
#define GAME_ITHINK_CLIMBROPE_H

// The file name is made up (the original's isn't known).
// IThink_ClimbRope, the HangingRope's think part: a rope that a climber moves along and swings on.
// The script functions', animations' and bone's names are real; the other names are made up.
// A leftover: no level places a HangingRope.

#include "engine/objects/GameObject.h"
#include "game/objects/HangingRope.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/util/ValueArray.h"
#include "engine/physics/Rope.h"
#include "game/objects/RopeClimber.h"
#include "engine/macros.h"

class gmThread;
class gmMachine;
class FxP2P;

// The controller's callback
void NameClimbRopeAnims(void* a_part);

// An object whose touching the climber calls a script function
struct ClimbRopeTracked {
    /* 0x00 */ String m_function;
    /* 0x04 */ GameObjectHandle m_object;
    /* 0x08 */ Vector3 m_size;  // added to the climber's half size
};

// A Verlet rope with a mesh drawn through it, the climber on it and the objects it tracks
class IThink_ClimbRope : public IThink {
public:
    // Named after the animations' names
    enum {
        ANIM_HANG,
        ANIM_SLIDE,
        ANIM_CLIMB_UP,
        ANIM_CLIMB_DOWN,
        ANIM_SWING_LEFT,
        ANIM_SWING_RIGHT,
        ANIM_COUNT
    };

    IThink_ClimbRope()
        : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
        m_isLaidOut = false;
        m_climber = 0;
        m_rope = 0;
        m_mesh = 0;
        m_linkLength = 0.0f;
        m_ropeLength = 0.0f;
        m_animController.SetBlendTimes(0.25f, 0.25f);
        m_animController.m_owner = reinterpret_cast<AnimControllerOwner*>(this);
        m_animController.m_setupCallback = NameClimbRopeAnims;
        for (int i = 0; i < ARRAY_SIZE(m_anims); i++) {
            m_animController.AddEntry(&m_anims[i]);
        }
        m_animController.Reset();
    }
    virtual ~IThink_ClimbRope();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    GameObject* GetRopeObject() const { return IComponent::m_owner; }

    // Lays the rope out under its anchor; false until the anchor object is there
    bool LayOutRope();
    // Calls the function of each tracked object touching the climber, and drops it
    void CheckTracked();
    void RemoveTracked(int a_index) {
        if (a_index < m_tracked.m_size) {
            if (--m_tracked.m_size != a_index) {
                m_tracked.m_data[a_index] = m_tracked.m_data[m_tracked.m_size];
            }
            m_tracked.m_data[m_tracked.m_size].~ClimbRopeTracked();
        }
    }

    /* 0x28 */ bool m_isLaidOut;
    /* 0x2C */ RopeClimber* m_climber;
    /* 0x30 */ Rope* m_rope;
    /* 0x34 */ FxP2P* m_mesh;
    /* 0x38 */ float m_linkLength;
    /* 0x3C */ float m_ropeLength;
    /* 0x40 */ AnimController m_animController;
    /* 0x118 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x238 */ ValueArray<ClimbRopeTracked> m_tracked;
};

// The object type's data
struct ClimbRopeData : public HangingRopeData {
    /* 0x8C */ Vector3 m_gravity;
    /* 0x98 */ int m_iterations;
    /* 0x9C */ int m_linkCount;
    /* 0xA0 */ float m_linkLength;
    /* 0xA4 */ float m_climbSpeed;
    /* 0xA8 */ float m_swingDrag;
    /* 0xAC */ float m_swingFriction;
};

IThink* CreateIThink_ClimbRope(GameObject* a_object, ClimbRopeData* a_data);
// The mesh's pre-draw callback: copies the rope's points into it
void UpdateClimbRopeMesh(IThink* a_part);

// Named after their script functions (real); the gmf prefix is made up
int gmfAddTrackingObject(gmThread* a_thread);
int gmfRemoveTrackingObject(gmThread* a_thread);
int gmfLockController(gmThread* a_thread);
int gmfControllerInput(gmThread* a_thread);
int gmfSetController(gmThread* a_thread);
int gmfKnockClimber(gmThread* a_thread);
int gmfIsClimberKnocked(gmThread* a_thread);
int gmfGetSwingDirection(gmThread* a_thread);
int gmfGetRotationAngle(gmThread* a_thread);
int gmfSetAngularVelocity(gmThread* a_thread);

void BindClimbRopeLib(gmMachine* a_machine);

#endif
