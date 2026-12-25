#ifndef GAME_UNK_8026E97C_H
#define GAME_UNK_8026E97C_H

#include "game/ui/widgets/unk_8026E824.h"
#include "engine/physics/unk_8000C478.h"

// The colour change effect (unk_8026E97C.cpp). The names are made up.

// Changes a widget's colour over time
class Struct_8026E97C : public Struct_801EB0E0 {
public:
    // NON-MATCHING: first draft
    Struct_8026E97C(Struct_801E8300* w) : Struct_801EB0E0(w) {}
    virtual int fn_vt08();
    virtual int fn_vt0C();
    virtual void fn_vt14(float dt);
    virtual ~Struct_8026E97C();

    // Starts the change
    void fn_8026E97C(const Struct_801F_Color* color, float time);

    /* 0x10 */ Struct_801F_Color unk10;  // the colour it started from
    /* 0x14 */ Struct_801F_Color unk14;  // and the one it goes to
    /* 0x18 */ float unk18;            // the time so far
    /* 0x1C */ float unk1C;            // one over the time it takes
};

#endif
