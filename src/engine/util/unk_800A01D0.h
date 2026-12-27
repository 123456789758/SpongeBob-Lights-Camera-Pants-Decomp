#ifndef ENGINE_UNK_800A01D0_H
#define ENGINE_UNK_800A01D0_H

#include "engine/unk_types.h"

// The head of a list of links
struct Struct_800A01EC : public Struct_80008A8C {
    Struct_800A01EC() {
        unk0 = this;
        unk4 = this;
    }
    // 0x800A01D0
    // The first link, and whether there are none
    Struct_80008A8C* fn_800A01D0() {
        return unk0;
    }
    // 0x800A01D8
    bool fn_800A01D8() {
        return unk0 == this;
    }
    // 0x800A01EC
    // Takes the first link off (0 if there are none)
    Struct_80008A8C* fn_800A01EC() {
        if (fn_800A01D8()) {
            return 0;
        }
        Struct_80008A8C* first = unk0;
        first->unk0->unk4 = first->unk4;
        first->unk4->unk0 = first->unk0;
        return first;
    }
};

#endif
