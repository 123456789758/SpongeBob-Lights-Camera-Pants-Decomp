#ifndef ENGINE_MODULELIST_H
#define ENGINE_MODULELIST_H

// The file name is made up (the original's isn't known).
// The list of systems (modules) run each frame. The names are made up; unknown things keep their
// address names.

#include "engine/objects/parts/Module.h"
#include "engine/files/ResourceSystem.h"

// A list of modules. The game's screens are lists, and the screen manager is both a list and a
// module, so from 0x10 on the virtuals are named like Module's (the manager overrides both).
class ModuleList {
public:
    ModuleList();
    virtual ~ModuleList();
    // Called first by Start; screens create their modules in it
    // 0x8002A754
    virtual void CreateModules() {}
    // Start (dropping the ones that fail), update, draw and stop all modules
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();

    Module* GetModule(const char* a_name);
    bool AddModule(Module* a_module, const String& a_name);
    bool RemoveModule(Module* a_module);  // removes it

    /* 0x04 */ LinkList m_modules;  // the modules
};

#endif
