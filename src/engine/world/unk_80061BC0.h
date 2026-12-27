#ifndef ENGINE_UNK_80061BC0_H
#define ENGINE_UNK_80061BC0_H

#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/world/unk_80061FC8.h"

class Struct_8005DF84;

// The level being played (unk_80061BC0.cpp). The names are made up.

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

#endif
