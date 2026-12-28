#ifndef GAME_HANGINGROPE_H
#define GAME_HANGINGROPE_H

// The file name is made up (the original's isn't known).
// HangingRope, a rope hanging from another object that a character climbs; its think part is
// IThink_ClimbRope. The names are made up; unknown things keep their address names.
// A leftover: no level places a HangingRope, so nothing makes one.

#include "engine/objects/ScriptedObject.h"

struct HangingRopeData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
    /* 0x7C */ int m_controller;  // the pad that moves the climber
    /* 0x80 */ const char* m_meshName;
    /* 0x84 */ const char* m_anchorName;
    /* 0x88 */ const char* unk88;  // only copied to HangingRope::unk7C
};

class HangingRope : public ScriptedObject {
public:
    HangingRope(const GameObjectHandle& a_handle);
    virtual ~HangingRope();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();

    // Gives the blender the animation set
    void LoadAnimationSet();

    /* 0x70 */ String m_animSetName;
    /* 0x74 */ String m_meshName;
    /* 0x78 */ String m_anchorName;
    /* 0x7C */ String unk7C;  // set from HangingRopeData::unk88, never read
    /* 0x80 */ int m_controller;
    /* 0x84 */ bool m_isControllerLocked;  // the stick below is used, not the pad
    /* 0x88 */ float m_inputX;
    /* 0x8C */ float m_inputY;
};

#endif
