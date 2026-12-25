#ifndef GAME_UNK_800A6218_H
#define GAME_UNK_800A6218_H

// The effects (unk_800A6218.cpp): the base of an effect read from an fx file. Placeholder names
// throughout.

struct RwStream;

// An effect: how long it has played, and how it's made, stepped on, drawn and read. fn_vt10 says
// which kind it is.
class Struct_800A62A4 {
public:
    // (declared before the virtuals: the vtable pointer comes after it)
    /* 0x00 */ float unk0;

    Struct_800A62A4() : unk0(0.0f) {}
    // 0x80021CCC
    virtual ~Struct_800A62A4() {}
    // Makes a new effect of the same kind
    virtual Struct_800A62A4* fn_vt0C();
    // Its kind (1 is the particle effect, 2 the model's)
    virtual int fn_vt10() = 0;
    // Steps it on by dt
    virtual void fn_vt14(float dt) = 0;
    // Draws it
    virtual void fn_vt18() = 0;
    // Reads it from an fx file
    virtual bool fn_vt1C(RwStream* stream, bool b);
};

// Reads an effect from an fx file
Struct_800A62A4* fn_800A62A4(RwStream* stream);

#endif
