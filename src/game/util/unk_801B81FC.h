#ifndef GAME_UNK_801B81FC_H
#define GAME_UNK_801B81FC_H

#include "types.h"
#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/math/unk_80093884.h"

// Rotation helpers (unk_801B81FC.cpp): a spinner that turns a matrix about an axis, getting up to
// speed, and two functions that turn a matrix towards a direction a step at a time. Placeholder
// names throughout.

// Turns a matrix about an axis
struct Struct_801B81FC {
    Struct_801B81FC(const Struct_80007C74& axis, float rampTime, float speed);
    // Starts getting up to speed again
    void fn_801B8228();
    // Turns m on by dt, at *speed from now on if it's given
    void fn_801B8234(float dt, RwMatrixTag* m, const float* speed);

    /* 0x00 */ Struct_80007C74 unk0;  // the axis
    /* 0x0C */ float unkC;            // the time it has been turning
    /* 0x10 */ float unk10;           // the speed
    /* 0x14 */ float unk14;           // the time it takes to get up to speed
};

// Turns m as far towards `to` from `from` as `step` allows (true once it's there); `axis` is used
// when they point opposite ways. It writes to the caller's vectors: both are normalized in place
// (`to` too, though it's declared const), and `to` is replaced when they're opposite
bool fn_801B82DC(RwMatrixTag* m, Struct_80007C74* from, const Struct_80007C74* to,
                 const Struct_80007C74* axis, float step);
// Turns m about Y towards dir, by up to step (true once it's there)
bool fn_801B8720(RwMatrixTag* m, const Struct_80007C74* dir, float step);

#endif
