#ifndef GAME_RRCONVEYER_H
#define GAME_RRCONVEYER_H

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

// Rubble Rabble: The conveyer's object (RRConveyer.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.

// The object of a conveyer, type GOT_RR_CONVEYER, whose think part is IThink_RR_Conveyer
class RRConveyer : public ScriptedObject {
public:
    RRConveyer(const GameObjectHandle& a_handle);
    virtual ~RRConveyer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x80120D80
    virtual unsigned int GetType() { return GOT_RR_CONVEYER; }
};

#endif
