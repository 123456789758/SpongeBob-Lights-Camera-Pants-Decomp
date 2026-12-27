#ifndef ENGINE_UNK_80009BD8_H
#define ENGINE_UNK_80009BD8_H

#include "engine/physics/unk_80009DAC.h"

// Which objects a query wants: unk0 stamps the objects seen (so each is reported once), unk4 is a
// mask tested against one of the objects' masks, picked by unk8 and unk9
struct Struct_80009BF8 {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ bool unk8;
    /* 0x09 */ bool unk9;
};

struct Struct_80009BD8;

// A link in a hash chain
struct Struct_800098DC {
    /* 0x00 */ Struct_80009BD8* unk0;
};

// An object's entry: in a hash chain and in a tree node's list
struct Struct_80009BD8 : Struct_800098DC, Struct_80008A8C {
    // 0x80009BD8
    Struct_80009DAC* fn_80009BD8() { return unkC; }
    // 0x80009BE0
    Struct_80007C74* fn_80009BE0() {
        Struct_80009DAC* o = unkC;
        return &o->unk3C;
    }
    // 0x80009BEC
    Struct_80007C74* fn_80009BEC() {
        Struct_80009DAC* o = unkC;
        return &o->unk30;
    }

    // 0x80009BF8
    // Whether the object passes the filter (false if the query has already seen it)
    bool fn_80009BF8(const Struct_80009BF8* f) {
        if (unkC->unk54 == f->unk0) {
            return false;
        }
        unkC->unk54 = f->unk0;
        if (f->unk9) {
            return (f->unk4 & unkC->unk58) > 0;
        }
        if (f->unk8) {
            return (f->unk4 & (unkC->unk5C | unkC->unk60)) > 0;
        }
        return unkC->fn_blocks((Struct_80009DAC_Group)f->unk4);
    }

    /* 0x0C */ Struct_80009DAC* unkC;
};

#endif
