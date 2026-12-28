#ifndef GAME_CHARGEFLOORTILE_H
#define GAME_CHARGEFLOORTILE_H

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

// Charge!: a floor tile's object, whose think part is in IThink_Charge_FloorTile.cpp
// (ChargeFloorTile.cpp).
// The file name is made up (the original's isn't known), and so are the names.

class ChargeFloorTile : public ScriptedObject {
public:
    ChargeFloorTile(const GameObjectHandle& a_handle);
    virtual ~ChargeFloorTile();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x802B7A24
    virtual unsigned int GetType() { return GOT_CHARGE_FLOOR_TILE; }
};

#endif
