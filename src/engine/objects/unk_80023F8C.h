#ifndef ENGINE_UNK_80023F8C_H
#define ENGINE_UNK_80023F8C_H

#include "engine/unk_types.h"

class Struct_80021F3C;

// A part of an object: switched on and off, shown and hidden, and released (each part's type is
// made by its own unit)
class Struct_80023F8C {
public:
    Struct_80023F8C() { unk4 = 0; }
    Struct_80023F8C(Struct_80021F3C* o) { unk4 = o; }
    // 0x8002EB28
    virtual ~Struct_80023F8C() {}
    // Releases it
    virtual void fn_vt0C() = 0;
    // 0x8002CE84
    // Gives it to an object
    virtual void fn_vt10(Struct_80021F3C* o) { unk4 = o; }
    // 0x80023F90
    // Switches it on and off
    virtual bool fn_vt14() { return true; }
    // 0x80023F8C
    virtual void fn_vt18() {}
    // 0x80023F98
    // Shows or hides it
    virtual void fn_vt1C(bool show) {}

    // 0x80023F9C
    // The object it's a part of
    Struct_80021F3C* fn_80023F9C() { return unk4; }

    /* 0x04 */ Struct_80021F3C* unk4;
};

#endif
