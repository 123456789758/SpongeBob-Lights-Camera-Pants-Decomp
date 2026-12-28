#ifndef ENGINE_ANIMBLENDER_H
#define ENGINE_ANIMBLENDER_H

// The file name is made up (the original's isn't known).
// The animation blender (AnimBlender.cpp) and the animations it blends (AnimInstance.cpp).
// AnimInstance is a real name (a script type); the other names are made up. Unknown things keep
// their address names.

#include "engine/animation/AnimClip.h"
#include "engine/physics/Transform.h"

class gmUserObject;

// AnimInstance::m_flags
enum {
    ANIM_PAUSED = 1,
    ANIM_CYCLE = 2,
    ANIM_REVERSE = 4,
    ANIM_BLEND_OUT_AFTER = 8,  // one playing once holds its end and blends out after it
    ANIM_NO_EVENTS = 0x10,
    // Zero the root's move along these axes
    ANIM_NO_ROOT_X = 0x20,
    ANIM_NO_ROOT_Y = 0x40,
    ANIM_NO_ROOT_Z = 0x80,
    ANIM_UNK100 = 0x100,       // set by the scripts' SetRootRotation(0), never read
    ANIM_JUMP = 0x200          // go to the new time at the next step
};

// An animation playing in a blender, on an interpolator of its own, with a weight
struct AnimInstance : ListLink {  // real (script)
    // Starts a_clip (false if it can't)
    bool Init(AnimClip* a_clip, int a_unused);
    void Release();
    // Steps it on (false once it's finished)
    bool Update(float a_dt);
    // Brings its interpolator up to its time
    bool UpdateInterpolator();
    // Sets its speed to match a movement of a_speed
    void SetMotionSpeed(float a_speed);
    // Its user object in the scripts (made the first time)
    gmUserObject* GetUserObject();
    // Signals the scripts waiting on it
    void SignalScripts();
    // Calls a_callback with each event passed in the last step
    bool SendEvents(void (*a_callback)(const char* event, void* data), void* a_data);
    // Calls a_callback with each event from a_from up to a_to (true if there were any)
    bool SendEventsBetween(float a_from, float a_to, void (*a_callback)(const char* event, void* data), void* a_data);
    // How far through the animation it is (0 to 1)
    float GetPhase() { return m_time / m_anim->m_duration; }
    void SetPhase(float a_phase) {
        m_time = a_phase * m_anim->m_duration;
        m_lastTime = m_time;
    }

    /* 0x08 */ AnimClip* m_anim;  // the animation
    /* 0x0C */ RtAnimInterpolator* m_interpolator;
    /* 0x10 */ int unk10;              // never used
    /* 0x14 */ unsigned int m_flags;   // ANIM_ flags
    /* 0x18 */ float m_time;
    /* 0x1C */ float m_lastTime;            // the time before the last step
    /* 0x20 */ float m_jumpTime;            // the time to jump to
    /* 0x24 */ float m_blendInTime;            // the time it blends in over (0 once in)
    /* 0x28 */ float m_blendOutTime;            // the time it blends out over (above 0 while fading out)
    /* 0x2C */ float m_speed;
    /* 0x30 */ float m_weight;            // its weight now
    /* 0x34 */ float m_targetWeight;            // the weight it's to have
    /* 0x38 */ gmUserObject* m_userObject;    // its handle in the scripts
};

// A list head (empty, it points at itself)
struct AnimInstanceList : ListLink {
    AnimInstanceList() {
        m_next = this;
        m_prev = this;
    }
    // Nothing to do (the links aren't the list's)
    ~AnimInstanceList() {}
};

// What the blender does with the root (its flags)
enum {
    ROOT_STILL = 1,     // don't move it
    ROOT_UNTURNED = 2,  // don't turn it
    ROOT_HELD = 4       // with ROOT_STILL: keep it where the animations last put it
};

// Blends the animations playing on a hierarchy (by their weights) and keeps its root still, or moving
class AnimBlender {
public:
    AnimBlender();
    ~AnimBlender();
    // Sets the hierarchy (and the skin's bind pose, if there's a skin)
    void SetHierarchy(RpHAnimHierarchy* a_hierarchy, RpSkin* a_skin, bool a_modelling);
    // Steps the animations on, taking out the finished ones
    virtual bool StepAnims(float a_dt);
    // Blends the animations into the hierarchy (the bind pose if there are none)
    virtual bool ApplyPose();
    // 0x8001C9D0
    // Called before an animation is taken out
    virtual void OnAnimRemoved(AnimInstance* a_anim) {}
    // 0x8001C9CC
    // Called with each event an animation passes
    virtual void OnAnimEvent(AnimInstance* a_anim, const char* a_event) {}
    // Starts a_clip playing (NULL if it can't be)
    AnimInstance* Play(AnimClip* a_clip, int a_unused);
    // Takes an animation out, or all of them
    bool Remove(AnimInstance* a_anim);
    void RemoveAll();
    // A sphere round all the animations' spheres (false if there are none)
    bool GetBoundingSphere(Vector3* a_center, float* a_radius);

    /* 0x04 */ RpHAnimHierarchy* m_hierarchy;
    /* 0x08 */ Transform* m_bindPose;         // the bind pose (with a skin)
    /* 0x0C */ AnimInstanceList m_anims;   // the animations
    /* 0x14 */ Vector3 m_rootPos;           // the root's position in the blend
    /* 0x20 */ Vector3 m_heldRootPos;
    /* 0x2C */ unsigned int m_rootFlags;      // ROOT_ flags
    // The root's rotation in the blend (a quaternion)
    /* 0x30 */ float m_rootRotX;
    /* 0x34 */ float m_rootRotY;
    /* 0x38 */ float m_rootRotZ;
    /* 0x3C */ float m_rootRotW;
    /* 0x40 */ float m_easeBack;        // how much of the held position is left in the root's
    /* 0x44 */ unsigned int m_keyFrameType;
};

#endif
