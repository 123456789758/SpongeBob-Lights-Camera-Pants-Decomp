#ifndef GAME_CHARGEWIG_H
#define GAME_CHARGEWIG_H

#include "engine/objects/ModelObject.h"
#include "game/system/GameObjectType.h"

// Charge!: the object of the charge wig (ChargeWig.cpp), a leftover: no level places or creates
// one. Its think part is in IThink_Charge_Wig.cpp.
// The file name is made up (the original's isn't known), and so are the names; unknown things keep
// their address names.

class ChargeWig : public ModelObject {
public:
    ChargeWig(const GameObjectHandle& a_handle, int a_type);
    virtual ~ChargeWig();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x800F5B00
    virtual unsigned int GetType() { return GOT_CHARGE_WIG; }

    void LoadAnimSet();

    /* 0x70 */ const char* m_animSetName;
};

#endif
