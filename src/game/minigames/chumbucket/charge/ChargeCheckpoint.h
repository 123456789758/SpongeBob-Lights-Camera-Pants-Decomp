#ifndef GAME_CHARGECHECKPOINT_H
#define GAME_CHARGECHECKPOINT_H

#include "game/objects/AnimControlObject.h"
#include "game/system/GameObjectType.h"

// Charge!: a checkpoint's object, whose think part is in IThink_Charge_Checkpoint.cpp
// (ChargeCheckpoint.cpp).
// The file name is made up (the original's isn't known), and so are the names.

class ChargeCheckpoint : public AnimControlObject {
public:
    ChargeCheckpoint(const GameObjectHandle& a_handle, int a_type);
    virtual ~ChargeCheckpoint();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x802B6990
    virtual unsigned int GetType() { return GOT_CHARGE_CHECKPOINT; }
};

#endif
