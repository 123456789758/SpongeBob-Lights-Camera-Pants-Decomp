#ifndef GAME_CHARGETURNTABLE_H
#define GAME_CHARGETURNTABLE_H

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

// Charge!: the turntable's object, whose think part is in IThink_Charge_Turntable.cpp
// (ChargeTurntable.cpp).
// The file name is made up (the original's isn't known), and so are the names.

class ChargeTurntable : public ScriptedObject {
public:
    ChargeTurntable(const GameObjectHandle& a_handle);
    virtual ~ChargeTurntable();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x802B6AE4
    virtual unsigned int GetType() { return GOT_CHARGE_TURNTABLE; }
};

#endif
