#ifndef GAME_CREDITSMANAGER_H
#define GAME_CREDITSMANAGER_H

#include "engine/objects/ScriptedObject.h"

// The file name is made up (the original's isn't known).
// The credits screen's object. The names are made up.

// The object that shows the credits (object type 0x8B)
class CreditsManager : public ScriptedObject {
public:
    CreditsManager(const GameObjectHandle& a_handle);
    virtual ~CreditsManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
