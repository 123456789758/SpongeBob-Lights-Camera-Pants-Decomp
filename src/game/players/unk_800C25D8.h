#ifndef GAME_UNK_800C25D8_H
#define GAME_UNK_800C25D8_H

#include "engine/unk_types.h"

// One of the probes a character looks for walls around it with: which way it looks, how much it's
// blocked in that way, how far, and whether it's clear
struct Struct_800BE874_Probe {
    // 0x800C25D8
    Struct_800BE874_Probe() {}
    // Which way it looks
    void fn_way(Struct_80007C74* v) const {
        v->x = unk0;
        v->y = unk4;
        v->z = unk8;
    }
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ bool unk14;
};

#endif
