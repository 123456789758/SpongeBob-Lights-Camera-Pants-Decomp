#ifndef ENGINE_MODULE_H
#define ENGINE_MODULE_H

#include "engine/objects/GameObject.h"
#include "engine/animation/AnimBlender.h"
#include "engine/objects/RpClump.h"

// The file name is made up (the original's isn't known).
// Module, a system the game runs each frame, and IAnimate, an object's animation part
// (IAnimate.cpp). The names are made up; unknown things keep their address names.

class AnimController;
class gmMachine;

// RenderWare (only the parts used)
struct RpAtomic;
struct RpGeometry;
extern "C" {
RwMatrixTag* RwMatrixTransform(RwMatrixTag* m, const RwMatrixTag* transform, int combine);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
RwFrame* RwFrameForAllChildren(RwFrame* frame, RwFrame* (*cb)(RwFrame* frame, void* data), void* data);
RpHAnimHierarchy* RpHAnimFrameGetHierarchy(RwFrame* frame);
RpAtomic* RpSkinAtomicSetHAnimHierarchy(RpAtomic* atomic, RpHAnimHierarchy* h);
RpSkin* RpSkinGeometryGetSkin(RpGeometry* geometry);
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*cb)(RpAtomic* atomic, void* data), void* data);
}

// A system the game runs each frame (ModuleList keeps them). The destructor is inline: the systems'
// destructors all inline it.
class Module : public ListLink {
public:
    Module() : m_updateEnabled(true), m_drawEnabled(true), m_list(0) {}
    // 0x8002A6E8
    virtual ~Module() {}
    // Start, step, draw and stop
    virtual bool Start() = 0;
    virtual bool Update(float a_dt) = 0;
    virtual bool Draw(float a_dt) = 0;
    virtual bool Stop() = 0;
    // Told when stepping or drawing is switched on or off
    // 0x8002A74C
    virtual void OnSetUpdateEnabled(bool a_isOn) {}
    // 0x8002A750
    virtual void OnSetDrawEnabled(bool a_isOn) {}

    void SetUpdateEnabled(bool a_isOn) {
        m_updateEnabled = a_isOn;
        OnSetUpdateEnabled(a_isOn);
    }
    void SetDrawEnabled(bool a_isOn) {
        m_drawEnabled = a_isOn;
        OnSetDrawEnabled(a_isOn);
    }

    /* 0x0C */ bool m_updateEnabled;  // whether it's stepped on
    /* 0x0D */ bool m_drawEnabled;  // whether it's drawn
    /* 0x10 */ class ModuleList* m_list;  // the list it's on
    /* 0x14 */ String m_name;  // its name
};

// A bone's matrix as the engine copies it: member by member
struct BoneMatrixCopy {
    BoneMatrixCopy() {}
    /* 0x00 */ RwV3d m_right;
    /* 0x0C */ unsigned int m_flags;  // MATRIX_ flags
    /* 0x10 */ RwV3d m_up;
    /* 0x1C */ unsigned int m_pad1;
    /* 0x20 */ RwV3d m_at;
    /* 0x2C */ unsigned int m_pad2;
    /* 0x30 */ RwV3d m_pos;
    /* 0x3C */ unsigned int m_pad3;
};

// A bone's matrix, as GetBoneMatrix returns it
struct BoneMatrix {
    BoneMatrix() {}
    // Takes the x of right, up, at and pos, then the y, then the z
    BoneMatrix(float a_rightX, float a_upX, float a_atX, float a_posX, float a_rightY, float a_upY,
               float a_atY, float a_posY, float a_rightZ, float a_upZ, float a_atZ, float a_posZ) {
        m_right.x = a_rightX;
        m_up.x = a_upX;
        m_at.x = a_atX;
        m_pos.x = a_posX;
        m_right.y = a_rightY;
        m_up.y = a_upY;
        m_at.y = a_atY;
        m_pos.y = a_posY;
        m_right.z = a_rightZ;
        m_up.z = a_upZ;
        m_at.z = a_atZ;
        m_pos.z = a_posZ;
        m_flags = 0;
        m_pad1 = 0;
        m_pad2 = 0;
        m_pad3 = 0;
    }
    BoneMatrix(const BoneMatrixCopy& a_other)
        : m_right(a_other.m_right), m_flags(a_other.m_flags), m_up(a_other.m_up), m_pad1(a_other.m_pad1),
          m_at(a_other.m_at), m_pad2(a_other.m_pad2), m_pos(a_other.m_pos), m_pad3(a_other.m_pad3) {}
    // RenderWare has to work out what kind of matrix it is again
    const RwMatrixTag* Changed() {
        m_flags &= ~MATRIX_IDENTITY;
        return reinterpret_cast<const RwMatrixTag*>(this);
    }

    /* 0x00 */ Vector3 m_right;
    /* 0x0C */ unsigned int m_flags;  // MATRIX_ flags
    /* 0x10 */ Vector3 m_up;
    /* 0x1C */ unsigned int m_pad1;
    /* 0x20 */ Vector3 m_at;
    /* 0x2C */ unsigned int m_pad2;
    /* 0x30 */ Vector3 m_pos;
    /* 0x3C */ unsigned int m_pad3;
} __attribute__((aligned(16)));

// BONE_SET_ bits: the sets of bones of AnimClip::m_boneMask and of IAnimate's a_mask. An animation plays in
// one set, in place of what played there. The names say what the game's animation files put in each set.
enum {
    BONE_SET_WALK = 1 << 3,    // the walks, and climbing up and down
    BONE_SET_RUN = 1 << 4,     // the runs
    BONE_SET_UNK20 = 1 << 5,   // too mixed to name: jumps, pickups, throws, the custom animations of scripts
    BONE_SET_UNK40 = 1 << 6,   // no common kind of animation; Blistering Barnacles' rope pull is one
    BONE_SET_ALL = -1
};

class IAnimate : public IThink, public AnimBlender {
public:
    IAnimate() : IThink(0, UPDATE_IN_SHOWN_ZONE | UPDATE_IF_DRAWN, 0) {
        m_isBlended = false;
        m_controller = 0;
        m_blendTime = 1.033335f;
        m_limitsBlendRate = false;
    }
    virtual ~IAnimate();
    virtual void Update(float a_dt);
    virtual void Release();
    // Writes at most a_max of the animations on the bone sets in a_mask (BONE_SET_ bits) to a_out
    virtual int GetAnimations(AnimInstance** a_out, int a_mask, int a_max);
    // Fades all the animations out over a_time (a_mask isn't used)
    virtual void StopAnimations(float a_time, int a_mask);
    // Plays an animation on its bone set, a_keepPhase at the phase of the one already there
    virtual AnimInstance* PlayAnimation(AnimClip* a_animData, int a_unused, bool a_keepPhase);
    // Makes the animations on the sets in a_mask last a_time, or play at a_speed
    virtual void SetMotionSpeed(float a_time, int a_mask);
    virtual void SetSpeed(float a_speed, int a_mask);
    virtual bool ApplyPose();
    virtual void OnAnimRemoved(AnimInstance* a_animation);
    virtual void OnAnimEvent(AnimInstance* a_animation, const char* a_event);
    // Whether it's done
    virtual bool IsDone();

    void Setup(GameObject* a_object, RpHAnimHierarchy* a_hierarchy, RpSkin* a_skin, bool a_modelling);
    // A bone's position and matrix, in the world or (a_local) relative to the object
    Vector3 GetBonePosition(int a_bone, bool a_local);
    BoneMatrix GetBoneMatrix(int a_bone, bool a_local);

    /* 0x70 */ AnimInstance* m_playing[2][8];  // for each bone set, the second fading in
    /* 0xB0 */ AnimController* m_controller;         // the controller, or NULL
    /* 0xB4 */ float m_blendTime;              // time since the bones were last blended
    /* 0xB8 */ bool m_limitsBlendRate;         // blend at most 30 times a second
    /* 0xB9 */ bool m_isBlended;               // blended this frame
};

IAnimate* CreateIAnimate();
// The animation hierarchy of a clump's frames
RpHAnimHierarchy* GetClumpHierarchy(RpClump* a_clump);
// Gives the clump's skins the hierarchy
bool SetClumpHierarchy(RpClump* a_clump, RpHAnimHierarchy* a_hierarchy);
RpSkin* GetClumpSkin(RpClump* a_clump);
// Registers the script functions of animations for objects of a_type, and the AnimInstance type
void BindAnimInstanceLib(gmMachine* a_machine, int a_type);

// The skeleton the animations move
inline RpHAnimHierarchy* HierarchyOf(const IAnimate* a_animate) {
    return a_animate->AnimBlender::m_hierarchy;
}

#endif
