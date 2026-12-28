#ifndef GAME_TWSCENERY_H
#define GAME_TWSCENERY_H

#include "game/objects/AnimControlObject.h"
#include "game/system/GameObjectType.h"

// Tethered & Weathered: The object of type 0x41 (TWScenery.cpp): like type 0x40's
// (AnimControlObject), but its think part blends the animations by the wind (IThink_TW_WindAnim).
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

class TWScenery : public AnimControlObject {
public:
    TWScenery(const GameObjectHandle& a_handle, int a_type);
    virtual ~TWScenery();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // 0x80126BD8
    virtual unsigned int GetType() { return GOT_TW_SCENERY; }
};

#endif
