#ifndef ENGINE_UNK_80061BC0_H
#define ENGINE_UNK_80061BC0_H

#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/files/unk_80063AFC.h"

class Struct_8005DF84;

// The level being played and the list of systems run each frame (unk_80061BC0.cpp). The names are
// made up.

// The level being played: a system that makes the world and loads a level into it
class Struct_80061BC0 : public Struct_8002A6E8 {
public:
    Struct_80061BC0();
    virtual ~Struct_80061BC0();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();
    virtual void fn_vt1C(bool b);
    // Loads the level with that name
    virtual bool fn_vt24(const char* name);
    // Unloads it
    virtual void fn_vt28();
    // Makes the world
    virtual Struct_8005DF84* fn_vt2C();

    /* 0x18 */ bool unk18;  // whether there's no room to start in
    /* 0x1C */ Struct_8005DF84* unk1C;  // its world
};

// The systems run each frame. The game's screens are lists, and the screen manager is both a list
// and a system, so from 0x10 on the virtuals have the names of the system's: the screen manager's
// override them too
class Struct_80061FC8 {
public:
    Struct_80061FC8();
    virtual ~Struct_80061FC8();
    // Nothing here (the screens make their systems in it)
    virtual void fn_8002A754();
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
