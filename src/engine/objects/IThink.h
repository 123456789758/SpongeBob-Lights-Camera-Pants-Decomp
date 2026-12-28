#ifndef ENGINE_ITHINK_H
#define ENGINE_ITHINK_H

// The file name is made up (the original's isn't known).
// IThink, the base of the parts that the world updates each frame. The names are made up (IThink
// follows the minigames' IThink<Name> classes); unknown things keep their address names.

#include "engine/objects/IComponent.h"

// IThink::m_updateFlags: when the world updates the part
enum {
    UPDATE_ALWAYS = 1,
    UPDATE_IN_LOADED_ZONE = 2,
    UPDATE_IN_SHOWN_ZONE = 4,
    UPDATE_IF_DRAWN = 8,    // only if its object's model was drawn lately
    UPDATE_BY_OWNER = 0x10  // not put on the world's lists: whatever has it calls Update
};

// IThink's first base: the state of its updates
class IThinkBase {
public:
    IThinkBase() {
        m_waitSteps = -1;
        m_lastUpdateTime = 0;
    }
    /* 0x00 */ unsigned int m_waitSteps;  // updates still to skip
    /* 0x04 */ int m_lastUpdateTime;           // the time of the last update (ms)
};

// A part of an object that's updated while the object is in a zone (it's on one of the world's
// lists then)

class IThink : public IThinkBase,
                        public IComponent,
                        public ListLink {
public:
    IThink(GameObject* a_object, unsigned int a_updateFlags, int a_unk20);
    virtual ~IThink();
    virtual void Update(float a_dt) = 0;
    // 0x80023FA4
    virtual bool Activate() { return true; }
    // 0x8002CE94
    virtual void OnPause() {}  // called when the level stops updating (a pause, probably)
    // 0x8002CE98
    // Sets a property from text, for the scripts' IThinkMessage (0 if it has no such property)
    virtual int SetProperty(const char* a_name, const char* a_value) { return 0; }

    /* 0x1C */ unsigned int m_skipSteps;  // updates skipped between two
    /* 0x20 */ int unk20;                 // 1 while IMove skips updates, never read
    /* 0x24 */ unsigned int m_updateFlags;  // UPDATE_ flags
};

#endif
