#ifndef ENGINE_LEVELMODULE_H
#define ENGINE_LEVELMODULE_H

// The file name is made up (the original's isn't known).
// The module of the level being played. The names are made up; unknown things keep their address
// names.

#include "engine/objects/parts/Module.h"
#include "engine/files/ResourceSystem.h"
#include "engine/world/ModuleList.h"

class World;

// The level being played: a module that makes the world and loads a level into it
class LevelModule : public Module {
public:
    LevelModule();
    virtual ~LevelModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();
    virtual void OnSetUpdateEnabled(bool a_updated);
    // Loads the level with that name
    virtual bool LoadLevel(const char* a_name);
    // Unloads it
    virtual void UnloadLevel();
    // Makes the world (the game makes its own kind)
    virtual World* CreateWorld();

    /* 0x18 */ bool m_noStartZone;  // the level has no start zone
    /* 0x1C */ World* m_world;  // the world (NULL if none)
};

#endif
