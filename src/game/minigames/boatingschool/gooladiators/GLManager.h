#ifndef GAME_GLMANAGER_H
#define GAME_GLMANAGER_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

// Goo-ladiators: the manager object (type 0x49) of the arena, a large platform surrounded by goo.
// The file name is made up (the original's isn't known). The names are made up.

class GLManager : public ScriptedObject {
public:
    GLManager(const GameObjectHandle& a_handle);
    virtual ~GLManager();
    // Also makes its IThink_GL_Manager think part
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x8014DBC4
    virtual unsigned int GetType() { return GOT_GL_MANAGER; }
};

#endif
