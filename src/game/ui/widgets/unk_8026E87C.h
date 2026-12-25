#ifndef GAME_UNK_8026E87C_H
#define GAME_UNK_8026E87C_H

#include "game/ui/widgets/unk_8026E824.h"

// The widgets' fade (unk_8026E87C.cpp). The names are made up.

// Fades to an alpha over time
class Struct_8026E87C : public Struct_801EB0E0 {
public:
    // NON-MATCHING: first draft
    Struct_8026E87C(Struct_801E8300* w) : Struct_801EB0E0(w) {}
    virtual int fn_vt08();
    virtual int fn_vt0C();
    virtual void fn_vt14(float dt);
    virtual ~Struct_8026E87C();

    // Starts the fade
    void fn_8026E87C(float alpha, float time);

    /* 0x10 */ float unk10;  // the alpha it started from
    /* 0x14 */ float unk14;  // and the one it goes to
    /* 0x18 */ float unk18;  // the time so far
    /* 0x1C */ float unk1C;  // one over the time it takes
};

#endif
