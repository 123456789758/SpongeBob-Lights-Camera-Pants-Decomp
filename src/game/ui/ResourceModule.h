#ifndef GAME_RESOURCEMODULE_H
#define GAME_RESOURCEMODULE_H

#include "game/ui/SBDisplayModule.h"

// The file name is made up (the original's isn't known).
// A base of modules that show layouts (ResourceModule.cpp), holding their resources. The names are made
// up.

class ResourceModule : public Module {
public:
    ResourceModule();
    virtual ~ResourceModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Stop();

    /* 0x18 */ ResourceSet m_resourceSet;
    /* 0x54 */ ResourceSetDesc m_resourceDesc;
    /* 0x60 */ ResourceUser m_resourceUser;
};

#endif
