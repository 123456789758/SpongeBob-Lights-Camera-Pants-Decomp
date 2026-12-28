#ifndef GAME_JJMANAGER_H
#define GAME_JJMANAGER_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"

// Jellyfish Jamboree: The manager's object (JJManager.cpp).
// The file name is made up (the original's isn't known). The names are made up.

class IThink_JJ_Manager;

// The object of the minigame's manager (GOT_JJ_MANAGER)
class JJManager : public ScriptedObject {
public:
    JJManager(const GameObjectHandle& a_handle);
    virtual ~JJManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

// The think part of the manager's object
IThink_JJ_Manager* JJ_GetManagerThink(GameObject* a_object);

#endif
