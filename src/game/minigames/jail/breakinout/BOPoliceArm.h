#ifndef GAME_BOPOLICEARM_H
#define GAME_BOPOLICEARM_H

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

// Breakin' Out: the police arm's object (BOPoliceArm.cpp).
// The names are made up.

class IThink_BO_PoliceArm;
struct FxP2P;

// What a police arm is made from
struct BOPoliceArmData : public ScriptedObjectData {
    /* 0x78 */ const char* m_armEffectName;
};

// A police arm (type 0x76)
class BOPoliceArm : public ScriptedObject {
public:
    BOPoliceArm(const GameObjectHandle& a_handle);
    virtual ~BOPoliceArm();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    IThink_BO_PoliceArm* GetThink();
    // 0x80225854
    virtual unsigned int GetType() { return GOT_BO_POLICE_ARM; }

    /* 0x70 */ union {
        int m_armEffectIndex;  // the effect's resource index, until it's loaded
        FxP2P* m_armEffect;
    };
};

#endif
