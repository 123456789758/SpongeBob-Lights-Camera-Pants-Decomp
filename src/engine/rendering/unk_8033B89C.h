#ifndef ENGINE_UNK_8033B89C_H
#define ENGINE_UNK_8033B89C_H

// RenderWare's particle emitter class (only the parts used): where each part of an emitter is is
// found through its property table. Placeholder names throughout.

struct Struct_8033B89C {
    /* 0x00 */ char unk0[8];
    // How many hold it
    /* 0x08 */ int unk8;
    /* 0x0C */ char unkC[4];
    // Where its properties are
    /* 0x10 */ void* unk10;
};

#endif
