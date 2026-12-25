#ifndef GAME_UNK_80200FD0_H
#define GAME_UNK_80200FD0_H

#include "engine/unk_types.h"
#include "engine/camera/unk_8004CF80.h"
#include "engine/math/unk_80096AA4.h"

// The car race's camera tracks (unk_80200FD0.cpp). The names are made up.

// A key of a camera track: where the camera is, how it's turned and its field of view
struct Struct_80201490_Key {
    // 0x802013D0
    Struct_80201490_Key() {}
    /* 0x00 */ int unk0;  // not 0: the camera jumps to it
    /* 0x04 */ float unk4;  // its time
    /* 0x08 */ RwV3d unk8;
    /* 0x14 */ RtQuat unk14;
    /* 0x24 */ float unk24;
};

// A camera track (the "camtrack" resources)
class Struct_80201490 {
public:
    Struct_80201490(unsigned short count, unsigned short x, float length)
        : unk8(count), unkA(x), unkC(length) {
        if (unk8 != 0) {
            unk4 = new Struct_80201490_Key[unk8];
        } else {
            unk4 = 0;
        }
    }
    virtual ~Struct_80201490();

    // The camera at time (false if the track doesn't cover it)
    bool fn_80200FD0(float time, Struct_80007C74* pos, RtQuat* q, float* fov, bool loop);

    /* 0x04 */ Struct_80201490_Key* unk4;
    /* 0x08 */ unsigned short unk8;  // how many keys
    /* 0x0A */ unsigned short unkA;
    /* 0x0C */ float unkC;  // how long it is
};

#endif
