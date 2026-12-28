#ifndef GAME_MINIMAP_H
#define GAME_MINIMAP_H

#include "engine/objects/ScriptedObject.h"

// The file name is made up (the original's isn't known).
// The mini map's object (MiniMap.cpp). The names are made up.

// Object type 0x8C
class MiniMap : public ScriptedObject {
public:
    MiniMap(const GameObjectHandle& a_handle);
    virtual ~MiniMap();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
