#ifndef GAME_BBPLANK_H
#define GAME_BBPLANK_H

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

// Blistering Barnacles: the plank's object (type 0x34).
// The file name is made up (the original's isn't known). The names are made up.

class World;

class BBPlank : public ScriptedObject {
public:
    BBPlank(const GameObjectHandle& a_handle);
    virtual ~BBPlank();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x800EF10C
    virtual unsigned int GetType() { return GOT_BB_PLANK; }
};

#endif
