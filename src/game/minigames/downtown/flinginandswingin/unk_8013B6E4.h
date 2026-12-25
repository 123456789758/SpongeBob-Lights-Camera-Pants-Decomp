#ifndef GAME_UNK_8013B6E4_H
#define GAME_UNK_8013B6E4_H

#include "engine/objects/unk_80021BB0.h"

// Flingin' & Swingin': The tiny part of the connection object (unk_8013B6E4.cpp). Placeholder names
// throughout.

// The tiny part the connection object has (made by fn_8013B74C): it only has to exist
class Struct_8013B6E4 : public Struct_8002CE84 {
public:
    Struct_8013B6E4(Struct_80021F3C* o) : Struct_8002CE84(o, 4, 0) {}
    virtual ~Struct_8013B6E4();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on
    virtual bool fn_vt14();
    // Releases it, and its other release
    virtual void fn_vt0C();
    virtual void fn_vt18();
};

// Makes the connection object's part
Struct_8002CE84* fn_8013B74C(Struct_80021F3C* o, Struct_80022270* data);

#endif
