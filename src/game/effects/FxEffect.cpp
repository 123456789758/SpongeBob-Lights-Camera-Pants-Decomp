// The file name is made up (the original's isn't known).
// The effects read from fx files: the part they share (making another of the same type, and reading
// one from a file). The names are made up; unknown ones keep their addresses.
#include "game/effects/FxEffect.h"
#include "game/effects/FxMesh.h"
#include "game/effects/FxP2P.h"

extern "C" {
RwStream* RwStreamReadInt32(RwStream* a_stream, int* a_ints, unsigned int a_size);
}

static inline FxEffect* NewFxEffect(int a_type) {
    switch (a_type) {
    case FX_TYPE_P2P:
        return new FxP2P;
    case FX_TYPE_MESH:
        return new FxMesh;
    default:
        return 0;
    }
}

// 0x800A6218
FxEffect* FxEffect::Clone() {
    return NewFxEffect(GetType());
}

// 0x800A629C
bool FxEffect::Read(RwStream* a_stream, bool a_unused) {
    return true;
}

// 0x800A62A4
FxEffect* ReadFxEffect(RwStream* a_stream) {
    int type;
    RwStreamReadInt32(a_stream, &type, sizeof(type));
    FxEffect* effect = NewFxEffect(type);
    //! @bug: for a type that isn't 1 or 2 effect is NULL, and calling Read through it crashes. The
    //! game's fx files only have those two types.
#if FIX_BUGS
    if (effect == 0) {
        return 0;
    }
#endif
    if (!effect->Read(a_stream, false)) {
        delete effect;
        effect = 0;
    }
    return effect;
}
