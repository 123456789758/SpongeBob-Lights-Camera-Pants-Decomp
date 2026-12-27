#ifndef ENGINE_UNK_80061FC8_H
#define ENGINE_UNK_80061FC8_H

#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/files/unk_80063AFC.h"

// The list of systems run each frame (unk_80061FC8.cpp). The names are made up.

// The systems run each frame. The game's screens are lists, and the screen manager is both a list
// and a system, so from 0x10 on the virtuals have the names of the system's: the screen manager's
// override them too
class Struct_80061FC8 {
public:
    Struct_80061FC8();
    virtual ~Struct_80061FC8();
    // Nothing here (the screens make their systems in it)
    // 0x8002A754
    virtual void fn_8002A754() {}
    // Starts them all (taking out the ones that don't), steps them on, draws them and stops them
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();

    // The one with the given name, and adds one and takes one out
    Struct_8002A6E8* fn_8006202C(const char* name);
    bool fn_800620CC(Struct_8002A6E8* s, const Struct_8009A2A8& name);
    bool fn_80062118(Struct_8002A6E8* s);

    /* 0x04 */ Struct_80068FE4 unk4;
};

#endif
