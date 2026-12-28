#ifndef GAME_SEAHORSESTAMPEDEBALL_H
#define GAME_SEAHORSESTAMPEDEBALL_H

#include "engine/objects/ScriptedObject.h"

// Seahorse Stampede: The ball's object (SeaHorseStampedeBall.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.

// The ball's object, whose think part is IThink_SeaHorseStampede_Ball
class SeaHorseStampedeBall : public ScriptedObject {
public:
    SeaHorseStampedeBall(const GameObjectHandle& a_handle);
    virtual ~SeaHorseStampedeBall();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
