#ifndef GAME_BOJAILFISH_H
#define GAME_BOJAILFISH_H

#include "engine/objects/ScriptedObject.h"
#include "engine/util/SharedString.h"
#include "game/system/GameObjectType.h"

// Breakin' Out: the inmates' object (BOJailfish.cpp).
// The names are made up.

class IThink_BO_Jailfish;

// What an inmate is made from
struct BOJailfishData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
};

// An inmate, a jailfish (type 0x74)
class BOJailfish : public ScriptedObject {
public:
    BOJailfish(const GameObjectHandle& a_handle);
    virtual ~BOJailfish();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // Loads the animation set
    void LoadAnimations();
    IThink_BO_Jailfish* GetThink();
    // 0x80225A7C
    virtual unsigned int GetType() { return GOT_BO_JAILFISH; }

    /* 0x70 */ String m_animSetName;
};

// The inmate's think part
inline IThink_BO_Jailfish* GetInmateThink(GameObject* a_object) {
    return static_cast<BOJailfish*>(a_object)->GetThink();
}

#endif
