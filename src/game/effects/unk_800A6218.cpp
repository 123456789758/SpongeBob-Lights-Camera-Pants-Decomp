// The file name is made up (the original's isn't known).
// The effects read from fx files: the base every effect shares (how a new one of the same kind is
// made, and how one is read from a file). The names are made up.
#include "game/effects/unk_800A6218.h"
#include "game/effects/unk_800A6384.h"
#include "game/effects/unk_800A6FC4.h"

extern "C" {
RwStream* RwStreamReadInt32(RwStream* stream, int* ints, unsigned int size);
}

// Makes an effect of a kind (0 if there's no such kind)
static inline Struct_800A62A4* fn_makeEffect(int kind) {
    switch (kind) {
    case 1:
        return new Struct_800A76D8;
    case 2:
        return new Struct_800A6F80;
    default:
        return 0;
    }
}

// 0x800A6218
Struct_800A62A4* Struct_800A62A4::fn_vt0C() {
    return fn_makeEffect(fn_vt10());
}

// 0x800A629C
bool Struct_800A62A4::fn_vt1C(RwStream* stream, bool b) {
    return true;
}

// 0x800A62A4
Struct_800A62A4* fn_800A62A4(RwStream* stream) {
    int kind;
    RwStreamReadInt32(stream, &kind, sizeof(int));
    Struct_800A62A4* fx = fn_makeEffect(kind);
    if (!fx->fn_vt1C(stream, false)) {
        delete fx;
        fx = 0;
    }
    return fx;
}
