#ifndef GAME_ITHINK_BO_JAILFISH_H
#define GAME_ITHINK_BO_JAILFISH_H

#include "engine/objects/GameObject.h"
#include "engine/math/MatrixUtil.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/memory/EngineHeap.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/jail/breakinout/IThink_BO_Manager.h"

// Breakin' Out: the inmates' think part (IThink_BO_Jailfish.cpp).
// The names are made up; unknown things keep their address names.

class gmMachine;
class BOManager;

// One step of a queued move: how long it takes, what it's relative to, where it goes and how, and the
// script event called when it's done
struct BO_Step {
    enum {
        RELATIVE = 0x1,         // m_position is in m_object's frame
        PARENT = 0x2,           // the inmate is made m_object's child
        FALL = 0x4,             // only the fall, no sideways velocity
        LERP = 0x8,             // moved from the start to the goal as the time passes
        WORLD_OFFSET = 0x10,    // m_position is added to m_object's position, not turned by it
        FIXED_VELOCITY = 0x20,  // straight there, without gravity
        LOOK_AT_GOAL = 0x40,
        FACE_NEXT = 0x80,       // turns towards the next step's goal
        START_RELATIVE = 0x100  // the start moves with m_object too
    };

    BO_Step() : m_position(0.0f, 0.0f, 0.0f), m_flags(0) {}
    BO_Step(float a_time, const GameObjectHandle& a_object, const Vector3& a_position, unsigned int a_flags,
            const char* a_event = 0, const GameObjectHandle& a_eventTarget = GameObjectHandle())
        : m_time(a_time), m_object(a_object), m_position(a_position), m_flags(a_flags), m_event(a_event),
          m_eventTarget(a_eventTarget) {}

    /* 0x00 */ float m_time;
    /* 0x04 */ GameObjectHandle m_object;
    /* 0x08 */ Vector3 m_position;
    /* 0x14 */ unsigned int m_flags;  // the flags above
    /* 0x18 */ const char* m_event;
    /* 0x1C */ GameObjectHandle m_eventTarget;  // passed to the event
};

struct BO_StepNode {
    /* 0x00 */ BO_Step m_step;
    /* 0x20 */ BO_StepNode* m_prev;
    /* 0x24 */ BO_StepNode* m_next;
};

struct BO_StepList {
    BO_StepList() { m_first = m_last = 0; }
    ~BO_StepList() { Clear(); }

    // Adds a step to the end
    void Push(const BO_Step& a_step) {
        BO_StepNode* node = new (MemAlloc(sizeof(BO_StepNode), 0)) BO_StepNode;
        node->m_step = a_step;
        if (m_last == 0) {
            m_first = m_last = node;
            node->m_prev = node->m_next = 0;
        } else {
            m_last->m_next = node;
            node->m_prev = m_last;
            node->m_next = 0;
            m_last = node;
        }
    }
    void PopFront() {
        if (m_last != 0) {
            if (m_last == m_first) {
                MemFree(m_last);
                m_last = m_first = 0;
            } else {
                BO_StepNode* node = m_first;
                m_first = node->m_next;
                m_first->m_prev = 0;
                MemFree(node);
            }
        }
    }
    void Clear() {
        BO_StepNode* node = m_first;
        while (node != 0) {
            BO_StepNode* next = node->m_next;
            MemFree(node);
            node = next;
        }
        m_first = m_last = 0;
    }
    unsigned int GetCount() const {
        unsigned int count = 0;
        for (BO_StepNode* node = m_first; node != 0; node = node->m_next) {
            count++;
        }
        return count;
    }

    /* 0x00 */ BO_StepNode* m_first;
    /* 0x04 */ BO_StepNode* m_last;
};

// The queued steps, and how the first one is going
struct BO_StepQueue {
    BO_StepQueue()
        : m_start(0.0f, 0.0f, 0.0f), m_velocity(0.0f, 0.0f, 0.0f), m_facing(0.0f, 0.0f, 0.0f),
          m_turnSpeed(0.0f), m_elapsed(0.0f), m_isNewStep(false) {}

    /* 0x00 */ BO_StepList m_list;
    /* 0x08 */ Vector3 m_start;
    /* 0x14 */ Vector3 m_goal;
    /* 0x20 */ Vector3 m_velocity;
    /* 0x2C */ Vector3 m_facing;  // the direction it turns to
    /* 0x38 */ float m_turnSpeed;
    /* 0x3C */ float m_elapsed;
    /* 0x40 */ bool m_isNewStep;
};

// The values the think part takes from its data
struct IThink_BO_JailfishParams {
    /* 0x00 */ Vector3 m_landOffset;      // where on a springpad it lands
    /* 0x0C */ Vector3 m_flyOffset;       // from there over the wall
    /* 0x18 */ float m_jumpInTime;        // into the trolley
    /* 0x1C */ float m_settleTime;
    /* 0x20 */ float m_jumpOutTime;       // out of the trolley
    /* 0x24 */ float m_toSpringpadTime;
    /* 0x28 */ float m_overWallTime;
    /* 0x2C */ float m_spookTime;         // being thrown out
    /* 0x30 */ const char* m_managerName;
};

// What it's made from
struct IThink_BO_JailfishData {
    /* 0x00 */ char m_pad[0x7C];
    /* 0x7C */ IThink_BO_JailfishParams m_params;
};

// The two structs below are members that nothing but the constructors touches
struct BO_JailfishUnk114 {
    BO_JailfishUnk114()
        : unk0(0), unk4(0.0f), unk8(0.0f), unkC(0.0f), unk10(0.0f), unk14(0.0f), unk18(false),
          unk2C(0) {}
    ~BO_JailfishUnk114() {}

    /* 0x00 */ int unk0;          // set to 0, never read
    /* 0x04 */ float unk4;        // set to 0, never read
    /* 0x08 */ float unk8;        // set to 0, never read
    /* 0x0C */ float unkC;        // set to 0, never read
    /* 0x10 */ float unk10;       // set to 0, never read
    /* 0x14 */ float unk14;       // set to 0, never read
    /* 0x18 */ bool unk18;        // set to false, never read
    /* 0x1C */ Array<int> unk1C;  // never used
    /* 0x2C */ int unk2C;         // set to 0, never read
};

struct BO_JailfishUnk144 {
    BO_JailfishUnk144() {
        for (int i = 0; i < 7; i++) {
            unk0[i] = 0.0f;
        }
        unk1C = 3.4028235e38f;
        unk20 = 0.0f;
        unk24 = false;
    }

    /* 0x00 */ float unk0[7];  // set to 0, never read
    /* 0x1C */ float unk1C;    // set to FLT_MAX, never read
    /* 0x20 */ float unk20;    // set to 0, never read
    /* 0x24 */ bool unk24;     // set to false, never read
};

// A matrix, copied as a block
struct BO_AlignedMatrix {
    /* 0x00 */ RwMatrixTag m_matrix;
} __attribute__((aligned(16)));

class IThink_BO_Jailfish : public IThink {
public:
    enum {
        STATE_IN_TROLLEY,
        STATE_CLIMB_DOWN,
        STATE_READY,        // waiting at the bottom of the sheet
        STATE_CLIMB_UP,
        STATE_JUMP_IN,      // into a trolley
        STATE_BOUNCE_OVER,  // off a springpad, over the wall
        STATE_SPOOKED,      // thrown off a player
        STATE_RUN_BACK,
        STATE_GONE
    };
    enum {
        ANIM_IDLE,
        ANIM_RUN,
        ANIM_CLIMB_DOWN_SHEET,
        ANIM_SHEET_IDLE,
        ANIM_SHEET_JUMP,
        ANIM_SHEET_FALL_GROUND,
        ANIM_FREE_FALL,
        ANIM_CLIMB_UP_SHEET,
        ANIM_TROLLEY_JUMP,
        ANIM_SPRING_PAD_BOUNCE_FLY,
        ANIM_LAND_ON_GROUND,
        ANIM_COUNT
    };

    IThink_BO_Jailfish();
    virtual ~IThink_BO_Jailfish();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    GameObject* GetGameObject() { return IComponent::m_owner; }
    // Optimizes the matrix and sets the object's frame to it
    inline void SetFrameMatrix(RwMatrixTag* a_matrix);
    // Takes the object off its parent
    void Detach() {
        if (GetGameObject()->GetOrCreateHierarchy()->GetParent() != 0) {
            GetGameObject()->GetOrCreateHierarchy()->RemoveChild();
        }
    }

    static void SetUpAnimations(void* a_part);
    void JumpIntoTrolley(GameObjectHandle a_player, Vector3 a_contact, Vector3 a_settle, Vector3 a_slot);
    void BounceOverWall(GameObjectHandle a_player, GameObjectHandle a_springpad, const Vector3& a_jumpPosition,
                        float a_delay);
    void Spook(GameObject* a_player, bool a_isBySpotlight, bool a_isInTrolley);
    void ClimbUp(GameObjectHandle a_rope, Vector3 a_position);
    bool IsNearlyDown();
    bool IsCollectable();
    void ClearMoves();
    bool IsSolid();
    void SetState(int a_state, bool a_force);
    void UpdateAnimations(float a_dt);
    void UpdateClimbAnim(float a_dt);
    void UpdateGroundAnim(float a_dt);
    BOManager* GetManager();
    void SetPhysics(bool a_isOn);
    void PushClear(float a_dt, Vector3* a_obstacle);
    bool TryRestoreCollision(GameObject* a_object, Vector3* a_obstacle);
    void Unparent(bool a_isRestoring);
    void PlaceBeside(GameObject* a_player);
    void UpdateMoves(float a_dt);
    void UpdateRunBack(float a_dt);
    void FollowTrolley();
    // Calls the player's OnJailFishRescued
    void CallOnJailFishRescued();
    void MoveWithPlayer(GameObject* a_player);
    Vector3 GetGravity();
    Vector3 GetLaunchVelocity(Vector3 a_goal, float a_time);
    void StartStep(BO_StepNode* a_node, GameObject* a_object);
    void ResetMoves();

    /* 0x28 */ int m_state;
    /* 0x2C */ float m_stateTime;
    /* 0x30 */ BO_RopePlace m_escapePlace;   // where it runs back to, and the rope it climbs up
    /* 0x44 */ float m_climbPhase;           // how far through the climb down, 0 to 0.98
    /* 0x48 */ BO_StepQueue m_moves;
    /* 0x8C */ BO_RopePlace m_spawnPlace;    // where it climbs down
    /* 0xA0 */ Vector3 m_slotPosition;       // its place in the trolley
    /* 0xAC */ Vector3 m_push;               // the velocity PushClear gave it
    /* 0xB8 */ bool m_fellFromSheet;         // spooked on the way into the trolley
    /* 0xB9 */ bool m_isInCollision;
    /* 0xBA */ bool m_isPushingClear;
    /* 0xBC */ int m_group;                  // its collision masks, while it isn't climbing
    /* 0xC0 */ int m_blockMask;
    /* 0xC4 */ float unkC4;                  // set to FLT_MAX, never read
    /* 0xC8 */ float unkC8;                  // set to 0, never read
    /* 0xCC */ GameObjectHandle m_player;    // whose trolley it's in
    /* 0xD0 */ RenderMatrix m_trolleyFrame;  // its frame when it settled in the trolley
    /* 0x110 */ bool unk110;                 // set to false, never read
    /* 0x111 */ bool unk111;                 // never set to true
    /* 0x114 */ BO_JailfishUnk114 unk114;    // never used
    /* 0x144 */ BO_JailfishUnk144 unk144;    // never used
    /* 0x16C */ bool m_isJumpingOff;
    /* 0x16D */ bool m_isLanding;
    /* 0x16E */ bool m_isAnimStarted;
    /* 0x170 */ GameObjectHandle m_manager;
    /* 0x174 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x384 */ AnimController m_animController;
    /* 0x45C */ IThink_BO_JailfishParams m_params;
};

IThink_BO_Jailfish* CreateIThink_BO_Jailfish(GameObject* a_owner, IThink_BO_JailfishData* a_data);
void BindBOInmateLib(gmMachine* a_machine);
void BO_OnInmateAnimEvent(void* a_part, AnimControllerEntry* a_entry, const char* a_event);

#endif
