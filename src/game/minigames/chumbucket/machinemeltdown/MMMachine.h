#ifndef GAME_MMMACHINE_H
#define GAME_MMMACHINE_H

#include "engine/objects/GameObject.h"
#include "game/objects/AnimControlObject.h"

// Machine Meltdown: the machine object (MMMachine.cpp).
// The file and class names are made up (the originals aren't known).

class MMMachine : public AnimControlObject {
public:
    MMMachine(const GameObjectHandle& a_handle, int a_type);
    virtual ~MMMachine();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual unsigned int GetType();
};

#endif
