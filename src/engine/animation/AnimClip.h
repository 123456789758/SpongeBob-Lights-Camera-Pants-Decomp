#ifndef ENGINE_ANIMCLIP_H
#define ENGINE_ANIMCLIP_H

// The file name is made up (the original's isn't known).
// A shared, reference-counted wrapper round a RenderWare animation (made in AnimClip.cpp,
// released in AnimBlender.cpp), and the engine's views of RenderWare's animation hierarchy.
// The names are made up, apart from RenderWare's functions; unknown things keep their address names.

#include "engine/physics/CollisionObject.h"
#include "engine/util/SharedString.h"
#include "engine/physics/Transform.h"
#include "engine/animation/RtAnimTypes.h"

struct RwFrame;

// A hierarchy's interpolated frame
struct RpHAnimInterpFrame {
    /* 0x00 */ void* keyFrame1;
    /* 0x04 */ void* keyFrame2;
    // The rotation (a quaternion)
    /* 0x08 */ float rotationX;
    /* 0x0C */ float rotationY;
    /* 0x10 */ float rotationZ;
    /* 0x14 */ float rotationW;
    /* 0x18 */ float translationX;
    /* 0x1C */ float translationY;
    /* 0x20 */ float translationZ;
};

struct RpHAnimHierarchy {
    /* 0x00 */ unsigned int flags;  // flags
    /* 0x04 */ int numNodes;           // the number of nodes
    /* 0x08 */ Transform* unk8;        // part of RenderWare's struct, not used here
    /* 0x0C */ void* unkC;             // part of RenderWare's struct, not used here
    /* 0x10 */ void* unk10;            // part of RenderWare's struct, not used here
    /* 0x14 */ RwFrame* parentFrame;
    /* 0x18 */ RpHAnimHierarchy* unk18;           // part of RenderWare's struct, not used here
    /* 0x1C */ int unk1C;                         // part of RenderWare's struct, not used here
    /* 0x20 */ RtAnimInterpolator* interpolator;  // the current animation
};

struct RpSkin;

extern "C" {
void fn_8037CA48(RtAnimAnimation* anim);
int fn_8037CE58(RtAnimAnimation* anim);
RtAnimInterpolator* RtAnimInterpolatorCreate(int numNodes, int keyFrameSize);
void RtAnimInterpolatorDestroy(RtAnimInterpolator* interp);
int fn_8037CF68(RtAnimInterpolator* interp, RtAnimAnimation* anim);
void RtAnimInterpolatorSubAnimTime(RtAnimInterpolator* interp, float time);
void RtAnimInterpolatorAddAnimTime(RtAnimInterpolator* interp, float time);
void RtAnimInterpolatorSetCurrentTime(RtAnimInterpolator* interp, float time);
void RpDMorphAnimationDestroy(void* anim);
void RtAnimInterpolatorSetKeyFrameCallBacks(RtAnimInterpolator* interp, int type);
void RtAnimInterpolatorCopy(RtAnimInterpolator* out, RtAnimInterpolator* in);
void RtAnimInterpolatorBlend(RtAnimInterpolator* out, RtAnimInterpolator* in1, RtAnimInterpolator* in2, float alpha);
void fn_8032C154(RpHAnimHierarchy* hierarchy);
Transform* fn_8032C22C(RpHAnimHierarchy* hierarchy);
void RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy* hierarchy);
const Transform* RpSkinGetSkinToBoneMatrices(RpSkin* skin);
Transform* RwMatrixInvert(Transform* out, const Transform* in);
}

// A timed event of an animation
struct AnimEvent {
    /* 0x00 */ float m_time;   // when it is
    /* 0x04 */ String m_name;  // its name
};

// A growable array of events, destroyed when it's cleared (growing and copying are in
// AnimLoader.cpp)
struct AnimEventList {
    // The capacity a first grow starts from
    static unsigned int s_minCapacity;

    AnimEventList() {
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
        m_growBy = 0;
    }
    ~AnimEventList() { Clear(); }

    // Destroys every entry and frees them
    void Clear();
    // Grows the capacity to at least a_size
    void Reserve(unsigned int a_size, bool);
    AnimEventList& operator=(const AnimEventList& a_other);

    AnimEvent& operator[](unsigned int a_index) const { return m_data[a_index]; }

    /* 0x00 */ AnimEvent* m_data;  // the entries
    /* 0x04 */ unsigned int m_size;            // how many
    /* 0x08 */ unsigned int m_capacity;
    /* 0x0C */ unsigned int m_growBy;        // 0 for doubling
};

// A loaded animation
struct AnimClip {
    ~AnimClip() {
        if (m_rtAnim != 0) {
            fn_8037CA48(m_rtAnim);
        }
        if (m_morphAnim != 0) {
            RpDMorphAnimationDestroy(m_morphAnim);
            m_morphAnim = 0;
        }
    }
    AnimClip() {
        m_refCount = 1;
        m_rtAnim = 0;
        m_morphAnim = 0;
        m_boneMask = 0;
        m_numNodes = 0;
        m_duration = 0.0f;
        m_invDuration = 0.0f;
        m_motionDistance = 0.0f;
        m_motionSpeed = 0.0f;
        m_center.x = m_center.y = m_center.z = 0.0f;
        m_radius = 0.0f;
    }

    /* 0x00 */ int m_boneMask;  // the sets of bones it moves (BONE_SET_ bits)
    /* 0x04 */ int m_numNodes;
    /* 0x08 */ float m_duration;  // how long it lasts
    /* 0x0C */ float m_invDuration;
    /* 0x10 */ float m_motionDistance;
    /* 0x14 */ float m_motionSpeed;  // the speed it moves at: the distance over the duration
    // A sphere round it
    /* 0x18 */ Vector3 m_center;
    /* 0x24 */ float m_radius;
    /* 0x28 */ void* m_morphAnim;  // its morph animation
    /* 0x2C */ AnimEventList m_events;
    /* 0x3C */ RtAnimAnimation* m_rtAnim;
    /* 0x40 */ int m_refCount;
};

// A new one for a_rtAnim (with one reference)
AnimClip* CreateAnimClip(RtAnimAnimation* a_rtAnim);
// Drops a reference, destroying it with the last
void ReleaseAnimClip(AnimClip* a_clip);

#endif
