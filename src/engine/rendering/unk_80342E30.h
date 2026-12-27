#ifndef ENGINE_UNK_80342E30_H
#define ENGINE_UNK_80342E30_H

#include "engine/unk_types.h"
#include "engine/rendering/unk_8033B89C.h"

// RenderWare's particle emitter (only the parts used), and two of its properties: the standard
// settings and the particle tank. Placeholder names throughout.

struct RpAtomic;
struct Struct_800A91FC;
struct Struct_8033D994;

struct Struct_80342E30 {
    /* 0x00 */ char unk0[4];
    /* 0x04 */ unsigned int unk4;  // flags
    /* 0x08 */ char unk8[4];
    /* 0x0C */ Struct_8033B89C* unkC;
    // How many batches it has
    /* 0x10 */ int unk10;
    // How many particles it can have
    /* 0x14 */ int unk14;
    /* 0x18 */ Struct_8033D994* unk18;
    /* 0x1C */ char unk1C[4];
    /* 0x20 */ Struct_800A91FC* unk20;
    // How far its particles reach
    /* 0x24 */ float unk24;
};

// An emitter's standard settings
struct Struct_80342E30_Standard {
    /* 0x00 */ char unk0[4];
    // How many particles it can have
    /* 0x04 */ int unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ char unkC[4];
    // The force on the particles
    /* 0x10 */ RwV3d unk10;
    /* 0x1C */ char unk1C[0xC];
    /* 0x28 */ RwV3d unk28;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;
    /* 0x44 */ int unk44;
    /* 0x48 */ int unk48;
    /* 0x4C */ float unk4C;
    /* 0x50 */ float unk50;
    // How long a particle lives, and how much longer it can
    /* 0x54 */ float unk54;
    /* 0x58 */ float unk58;
    /* 0x5C */ RwV3d unk5C;
    /* 0x68 */ RwV3d unk68;
    /* 0x74 */ char unk74[0xC];
    /* 0x80 */ float unk80;
};

// An emitter's particle tank
struct Struct_80342E30_PTank {
    /* 0x00 */ char unk0[4];
    /* 0x04 */ int unk4;
    /* 0x08 */ unsigned int unk8;
    // How many particles it can have
    /* 0x0C */ int unkC;
    /* 0x10 */ char unk10[8];
    /* 0x18 */ RpAtomic* unk18;
};

#endif
