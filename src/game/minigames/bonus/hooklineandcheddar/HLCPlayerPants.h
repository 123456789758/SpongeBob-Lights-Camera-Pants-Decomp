#ifndef GAME_HLCPLAYERPANTS_H
#define GAME_HLCPLAYERPANTS_H

#include "engine/objects/ScriptedObject.h"
#include "engine/util/SharedString.h"

// Hook, Line & Cheddar: The stretching pants (type 0x8E, HLCPlayerPants.cpp) that pull a hooked
// player up. Their think part is IThink_HLC_PlayerPants.
// The file name is made up (the original's isn't known). The names are made up (after the level's
// "playerPants" objects); unknown things keep their address names.

// What the pants are made from
struct HLCPlayerPantsData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
    /* 0x7C */ float unk7C;  // only copied to unk74
    /* 0x80 */ float m_reach;
    /* 0x84 */ float unk84;  // past the level's data, only copied to unk7C
    /* 0x88 */ float unk88;  // past the level's data, only copied to unk80
};

class HLCPlayerPants : public ScriptedObject {
public:
    HLCPlayerPants(const GameObjectHandle& a_handle);
    virtual ~HLCPlayerPants();
    virtual bool Init(World* world, ObjectData* data);
    virtual void OnLoaded();
    virtual unsigned int GetType();

    /* 0x70 */ String m_animSetName;
    /* 0x74 */ float unk74;    // loaded from the level, never read
    /* 0x78 */ float m_reach;  // how far they stretch
    /* 0x7C */ float unk7C;    // copied from past the level's data, never read
    /* 0x80 */ float unk80;    // copied from past the level's data, never read
};

#endif
