#ifndef GAME_FSCLIMBINGHOLD_H
#define GAME_FSCLIMBINGHOLD_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/util/SharedString.h"
#include "game/system/GameObjectType.h"

// Flingin' & Swingin': A climbing hold (type 0x42), one of the pegs the players swing from.
// The file name is made up (the original's isn't known). The names are made up.

struct FSClimbingHoldData : public ScriptedObjectData {
    /* 0x78 */ const char* m_managerName;
    /* 0x7C */ int m_isSlingshot;  // above 0 for a springy (slingshot) peg
    /* 0x80 */ const char* m_linkedHoldName;  // another hold
    /* 0x84 */ const char* m_animSetName;
};

class FSClimbingHold : public ScriptedObject {
public:
    FSClimbingHold(const GameObjectHandle& a_handle);
    virtual ~FSClimbingHold();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x8014AAC0
    virtual unsigned int GetType() { return GOT_FS_CLIMBING_HOLD; }

    /* 0x70 */ String m_managerName;
    /* 0x74 */ bool m_isSlingshot;
    /* 0x78 */ String m_linkedHoldName;
    /* 0x7C */ String m_animSetName;
    /* 0x80 */ GameObjectHandle m_manager;
};

#endif
