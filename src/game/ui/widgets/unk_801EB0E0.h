#ifndef GAME_UNK_801EB0E0_H
#define GAME_UNK_801EB0E0_H

#include "engine/util/unk_8009A140.h"

class Struct_801E8300;

// The base class of the effects that run on a widget. The names are made up.

// An effect running on a widget (a fade, a throb, ...)
class Struct_801EB0E0 : public Struct_80008A8C {
public:
    Struct_801EB0E0() {}
    Struct_801EB0E0(Struct_801E8300* w) : unkC(w) {}
    // Its kind, and its sub-kind
    virtual int fn_vt08() = 0;
    virtual int fn_vt0C() = 0;
    // 0x801EB128
    // Not held, unless an effect says otherwise
    virtual bool fn_vt10() {
        return false;
    }
    virtual void fn_vt14(float dt) = 0;
    // 0x801EB0E0
    virtual ~Struct_801EB0E0() {}

    /* 0x0C */ Struct_801E8300* unkC;
};

#endif
