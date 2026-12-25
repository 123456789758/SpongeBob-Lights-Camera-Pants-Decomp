#ifndef GAME_UNK_80177750_H
#define GAME_UNK_80177750_H

#include "game/rendering/unk_801771DC.h"

// The pass that draws its atomics back to front, and the sky's pass (unk_80177750.cpp; some of the
// sky pass is in unk_801786C8.cpp). Placeholder names throughout.

// An atomic waiting in one of the back to front pass's slices, and the next one in it
struct Struct_80177E44_Node {
    /* 0x00 */ RpAtomic* unk0;
    /* 0x04 */ Struct_80177E44_Node* unk4;
};

// The pass that draws its atomics back to front: a list for each slice of depth, with a bit for each
// list that has atomics (type 0x11)
class Struct_80177E44 : public Struct_801771E0 {
public:
    Struct_80177E44(Struct_80175B84* renderer, int type, int flags);
    virtual ~Struct_80177E44();
    virtual int fn_vt10();
    virtual int fn_vt14();
    // Adds an atomic
    virtual RpAtomic* fn_vt20(RpAtomic* atomic);

    /* 0x14 */ Struct_80095A70 unk14;
    /* 0x28 */ Struct_80009A94<Struct_80177E44_Node*> unk28;
    /* 0x38 */ Struct_80009A94<unsigned long> unk38;
    /* 0x48 */ unsigned int unk48;    // how many slices
    /* 0x4C */ unsigned int unk4C;    // how many atomics
    /* 0x50 */ float unk50;  // the far plane
    /* 0x54 */ float unk54;  // one over it
    /* 0x58 */ unsigned int unk58;  // the lowest word of bits in use
    /* 0x5C */ unsigned int unk5C;  // and the highest
};

// The sky's pass (type 0x30): the atomics are drawn around the camera, with depth writes off
class Struct_801786C8 : public Struct_80177750 {
public:
    Struct_801786C8(Struct_80175B84* renderer, int type, int flags);
    virtual ~Struct_801786C8();
    virtual int fn_vt14();
};

// How far an atomic's middle is from the camera
float fn_80178488(RpAtomic* atomic);

#endif
