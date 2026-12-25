#ifndef ENGINE_UNK_8004C728_H
#define ENGINE_UNK_8004C728_H

#include "engine/util/unk_8009A140.h"
#include <new>

// An array of strings (its functions are in unk_80047788.cpp): the strings, how many there are,
// room for how many, and the step it grows by (0 to double)
struct Struct_8004C728 {
    Struct_8004C728() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    ~Struct_8004C728() { fn_8004C728(); }
    // Empties it
    void fn_8004C728();
    // Grows the room to at least n
    void fn_8004C7B8(unsigned int n, bool);
    // Makes it n strings long (new ones empty)
    void fn_8004C8C4(unsigned int n);
    void fn_add(const char* s) {
        if (unk4 >= unk8) {
            fn_8004C7B8(unk4 + 1, false);
        }
        new (&unk0[unk4]) Struct_8009A2A8(s);
        unk4++;
    }
    void fn_add(const Struct_8009A2A8& s) {
        if (unk4 >= unk8) {
            fn_8004C7B8(unk4 + 1, false);
        }
        new (&unk0[unk4]) Struct_8009A2A8(s);
        unk4++;
    }

    // The room a first grow starts from
    static unsigned int lbl_804E5548;

    Struct_8009A2A8* unk0;
    unsigned int unk4;
    unsigned int unk8;
    unsigned int unkC;
};

#endif
