#ifndef GAME_UNK_800AF0F4_H
#define GAME_UNK_800AF0F4_H

// What the game keeps in each atomic (unk_800AEF4C.cpp makes it; the lights, the animated materials
// and the fades use it). Placeholder names throughout.

struct RpAtomic;
struct Struct_800ABC78_Entry;
class Struct_800ABC78;

// An atomic's data: the animated material it uses (and the manager that keeps it), its flags, how it
// fades, and the lights lighting it (255 for none)
struct Struct_800AF0F4 {
    /* 0x00 */ Struct_800ABC78_Entry* unk0;
    /* 0x04 */ Struct_800ABC78* unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ unsigned short unk10;
    /* 0x12 */ unsigned short unk12;
    /* 0x14 */ unsigned char unk14;
    /* 0x15 */ unsigned char unk15;
    /* 0x16 */ unsigned char unk16;
    /* 0x17 */ unsigned char unk17;
    /* 0x18 */ unsigned char unk18;
    /* 0x19 */ unsigned char unk19;
    /* 0x1A */ unsigned char unk1A;
    /* 0x1B */ unsigned char unk1B;
    // The lights (as four bytes, or all at once)
    union {
        /* 0x1C */ unsigned char unk1C[4];
        /* 0x1C */ unsigned int unk1CAll;
    };
    /* 0x20 */ int unk20;
    /* 0x24 */ int unk24;
    // The atomic's render callback from before the renderer gave it its own
    /* 0x28 */ RpAtomic* (*unk28)(RpAtomic* atomic);
};

// A material's data: how its animation plays (the bits are named for where they are, counted from
// the least significant; the first fields are the most significant bits)
struct Struct_800AF790 {
    // Whether it has an animation, whether that loops, and whether it plays
    /* 0x00:0 */ unsigned int unk31 : 1;
    /* 0x00:1 */ unsigned int unk30 : 1;
    /* 0x00:2 */ unsigned int unk29 : 1;
    /* 0x00:3 */ unsigned int unk28 : 1;
    /* 0x00:4 */ unsigned int unk27 : 1;
    /* 0x00:5 */ unsigned int unk26 : 1;
    /* 0x00:6 */ unsigned int unk24 : 2;
    /* 0x00:8 */ unsigned int unk23 : 1;
    /* 0x00:9 */ unsigned int unk15 : 8;
    /* 0x00:17 */ unsigned int unk11 : 4;
    /* 0x00:21 */ unsigned int unk7 : 4;
    /* 0x00:25 */ unsigned int unk3 : 4;
    /* 0x00:29 */ unsigned int unk0 : 3;
};

// Where in an atomic its data is (RenderWare's plugin offset; unk_800AB6D8.cpp)
extern int lbl_804E6940;
// The same for a material's data (unk_800AB6D8.cpp)
extern int lbl_804E6948;

// A material's data
inline Struct_800AF790* fn_materialData(void* material) {
    return (Struct_800AF790*)((char*)material + lbl_804E6948);
}
// The same as one word, for code that reads or copies all of it at once
inline unsigned int* fn_materialWord(void* material) {
    return (unsigned int*)((char*)material + lbl_804E6948);
}

// An atomic's data
inline Struct_800AF0F4* fn_atomicData(void* atomic) {
    return (Struct_800AF0F4*)((char*)atomic + lbl_804E6940);
}

#endif
