#ifndef GAME_UNK_8026EAA4_H
#define GAME_UNK_8026EAA4_H

#include "game/ui/widgets/unk_8026E824.h"

// The movement effect (unk_8026EAA4.cpp). The names are made up.

// Moves a widget to a position over time
class Struct_8026EAA4 : public Struct_801EB0E0 {
public:
    // NON-MATCHING: first draft
    Struct_8026EAA4(Struct_801E8300* w) : Struct_801EB0E0(w) {}
    virtual int fn_vt08();
    virtual int fn_vt0C();
    virtual void fn_vt14(float dt);
    virtual ~Struct_8026EAA4();

    // Starts the move
    void fn_8026EAA4(float x, float y, float time, int mode);

    /* 0x10 */ Struct_801F_Size unk10;  // where it started
    /* 0x18 */ Struct_801F_Size unk18;  // and where it goes
    /* 0x20 */ float unk20;  // how far along it is (0 to 1)
    /* 0x24 */ float unk24;  // one over the time it takes
    /* 0x28 */ int unk28;    // the easing
};

#endif
