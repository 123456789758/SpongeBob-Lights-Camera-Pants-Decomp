#ifndef GAME_UNK_800DF3FC_H
#define GAME_UNK_800DF3FC_H

#include "game/players/unk_800BE874.h"

// A part with a single animation (unk_800DF3FC.cpp), which the object of unk_800DF2A8.cpp has.
// Placeholder names throughout.

// A part with a single animation, idle (the animation's type is 2)
class Struct_800DF480 : public Struct_800BE874 {
public:
    Struct_800DF480() {}
    virtual ~Struct_800DF480();
    // Releases it
    virtual void fn_vt0C();
    // 0x800DF5EC
    // Its animations
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 1;
        return unk39C;
    }
    // Names its animation: idle
    virtual void fn_vt58();
    virtual void fn_vt5C(Struct_8001C9D4* s, const char* event);

    /* 0x39C */ Struct_8001C9D4 unk39C[1];
};

// Makes the part for o from its data
Struct_800DF480* fn_800DF480(Struct_80021F3C* o, Struct_80022270* data);

#endif
