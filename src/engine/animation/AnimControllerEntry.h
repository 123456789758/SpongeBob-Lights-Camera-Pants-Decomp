#ifndef ENGINE_ANIMCONTROLLERENTRY_H
#define ENGINE_ANIMCONTROLLERENTRY_H

// The file name is made up (the original's isn't known).
// The animation controller (AnimControllerEntry.cpp) and the parts of other engine classes it uses.
// The names are made up; unknown things keep their address names.

#include "engine/animation/AnimBlender.h"
#include "engine/files/ResourceSystem.h"
#include "engine/util/SharedString.h"
#include "engine/files/CodeModule.h"

class gmUserObject;
class IAnimate;
class gmMachine;
class gmThread;

// An animation the controller plays
struct AnimControllerEntry {
    AnimControllerEntry();
    ~AnimControllerEntry();
    // How far through the animation it is (0 if it isn't playing)
    float GetPhase() const { return m_blend != 0 ? m_blend->GetPhase() : 0.0f; }
    void SetWeight(float a_weight) { m_weight = a_weight; }
    void SetSpeed(float a_speed) {
        if (m_blend != 0) {
            m_blend->m_speed = a_speed;
        }
    }
    // The AnimInstance playing it (NULL if none)
    AnimInstance* GetBlend() const { return m_blend; }
    // Brings back the one fading out (if none is playing)
    void Revive() {
        if (m_blend == 0 && m_fadingOut != 0) {
            m_blend = m_fadingOut;
            m_fadingOut = 0;
            m_blend->m_blendOutTime = 0.0f;
        }
    }

    /* 0x00 */ AnimClip* m_anim;            // the animation
    /* 0x04 */ AnimInstance* m_blend;            // playing it
    /* 0x08 */ AnimInstance* m_fadingOut;
    /* 0x0C */ float m_weight;                   // -1 for none
    /* 0x10 */ float m_lastWeight;                      // the weight before
    /* 0x14 */ unsigned int m_flags;               // the flags its AnimInstance gets
    /* 0x18 */ float m_blendInTime;                      // the time it blends in over
    /* 0x1C */ float m_blendOutTime;                      // the blend-out time it starts with (if above 0)
    /* 0x20 */ float m_fadeOutTime;                      // the time it fades out over once it has no weight
    /* 0x24 */ AnimControllerEntry* m_syncWith;  // the one it's fading with, whose phase it takes
    /* 0x28 */ String m_name;
    /* 0x2C */ int unk2C;                        // set to -1, never read
};

// The scripts' own animation, with what they wait on for it to finish
struct CustomAnim {
    CustomAnim() { m_entry = 0; }

    /* 0x00 */ AnimControllerEntry* m_entry;
    /* 0x04 */ Signal m_done;
    /* 0x14 */ int unk14[15];  // never used
};

// Views (only the parts used) of the part that owns a controller, its object and the object's world
struct AnimOwnerWorld {
    /* 0x00 */ int unk0;   // not used through this view
    /* 0x04 */ int unk4;   // not used through this view
    /* 0x08 */ int unk8;   // not used through this view
    /* 0x0C */ int unkC;   // not used through this view
    /* 0x10 */ int unk10;  // not used through this view
    /* 0x14 */ void* m_data;
};

struct AnimOwnerObject {
    /* 0x00 */ int unk0[20];  // not used through this view
    /* 0x50 */ AnimOwnerWorld* m_world;
};

struct AnimControllerOwner {
    /* 0x00 */ int unk0;  // not used through this view
    /* 0x04 */ int unk4;  // not used through this view
    /* 0x08 */ int unk8;  // not used through this view
    /* 0x0C */ AnimOwnerObject* m_owner;
};

void* FindPackDesc(void* a_data, const char* a_name);

// An animation set: a module exports it under the set's name
struct AnimSetName {  // an entry, as UnloadSet reads it without FIX_BUGS
    /* 0x00 */ const char* m_name;
    /* 0x04 */ int unk4;  // never read
};

struct AnimSetAnim {  // an entry, as OnLoaded reads it
    /* 0x00 */ const char* m_name;
    /* 0x04 */ const char* m_resourceName;
    /* 0x08 */ const char* m_axes;  // "x", "y", "z": the root moves it doesn't make
};

struct AnimSet {
    /* 0x00 */ int m_count;
    /* 0x04 */ void* m_anims;
};

// Plays named animations on a game object, cross-fading between them; the scripts can play one of
// their own over them
class AnimController : public ResourceUser {
public:
    AnimController();
    virtual ~AnimController();
    // Puts in the animation set's own animations (they've loaded)
    virtual void OnLoaded();
    // Sets the times entries blend in and fade out over
    void SetBlendTimes(float a_blendIn, float a_fadeOut);
    // Unloads the set, clears the entries and has the owner set them up again
    void Reset();
    // Adds an entry, takes one out
    void AddEntry(AnimControllerEntry* a_entry);
    void RemoveEntry(AnimControllerEntry* a_entry);
    // Call these before and after setting the entries' weights: the first clears them, the second
    // plays what they say
    void BeginUpdate(IAnimate* a_animate);
    void EndUpdate();
    // Weighs two entries (slow, then fast or NULL) to move at a_speed (false if it can't)
    bool BlendBySpeed(float a_speed, AnimControllerEntry* a_slow, AnimControllerEntry* a_fast);
    // Fades every entry, or one, out over a_time
    void FadeOutAll(float a_time);
    void FadeOut(float a_time, AnimControllerEntry* a_entry);
    // An AnimInstance is going; one of them has passed an event
    void OnAnimRemoved(AnimInstance* a_anim);
    void OnAnimEvent(AnimInstance* a_anim, const char* a_event);
    // Loads the named animation set from the world's data
    void LoadSet(const char* a_name);
    void UnloadSet();
    // Whether there's no set, or it has loaded
    bool IsSetLoaded();
    void SetPlaySpeed(float a_speed);
    // Clears the weights; with a_full also the animations and their times
    void ResetEntries(bool a_full);
    AnimControllerEntry* GetEntry(unsigned int a_index) { return m_entries.m_data[a_index]; }
    void MakeCustomAnim(ResourceFile* a_resource);
    void ApplyEntry(AnimControllerEntry* a_entry, IAnimate* a_animate);
    // Moves the loading of the set on
    void UpdateLoading() {
        if (m_hasSet && !m_setLoaded) {
            m_setFile.Update();
        }
    }

    /* 0x14 */ float m_blendInTime;
    /* 0x18 */ float m_fadeOutTime;
    /* 0x1C */ void (*m_setupCallback)(void* data);  // sets the entries up
    /* 0x20 */ void (*m_eventCallback)(void* data, AnimControllerEntry* entry, const char* event);
    /* 0x24 */ AnimControllerOwner* m_owner;     // the owner, given to those two
    /* 0x28 */ IAnimate* m_animate;
    /* 0x2C */ Array<AnimControllerEntry*> m_entries;
    /* 0x3C */ CustomAnim m_custom;
    /* 0x8C */ bool m_fadingOutEvents;                 // whether those fading out pass events on too
    /* 0x90 */ ResourceSet m_setFile;
    /* 0xCC */ bool m_hasSet;                 // a set is loaded or loading
    /* 0xCD */ bool m_setLoaded;                 // it has arrived
    /* 0xCE */ bool m_enabled;
    /* 0xD0 */ String m_setName;
    /* 0xD4 */ float m_playSpeed;                // the play speed
};

// Whether the controller has a set and that has loaded
static inline bool IsSetReady(const AnimController* a_controller) {
    return a_controller->m_hasSet && a_controller->m_setLoaded;
}
static inline bool IsSetReady(const AnimController& a_controller) {
    return a_controller.m_hasSet && a_controller.m_setLoaded;
}

// The entry's animation: moves it, its length, and the speed its root moves at (0 without one)
static inline void SetAnimPhase(AnimControllerEntry& a_entry, float a_phase) {
    if (a_entry.m_blend != 0) {
        a_entry.m_blend->SetPhase(a_phase);
    }
}
static inline float GetAnimDuration(const AnimControllerEntry& a_entry) {
    return a_entry.m_anim != 0 ? a_entry.m_anim->m_duration : 0.0f;
}
static inline float GetAnimMotionSpeed(const AnimControllerEntry& a_entry) {
    return a_entry.m_anim != 0 ? a_entry.m_anim->m_motionSpeed : 0.0f;
}

// How far through an animation is (0 for none)
static inline float GetPhaseOf(AnimInstance* a_blend) {
    return a_blend != 0 ? a_blend->GetPhase() : 0.0f;
}

#endif
