#ifndef GAME_UNK_801935E8_H
#define GAME_UNK_801935E8_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"

// Jellyfish Jamboree: The whirlpool object, type 0x56 (unk_801935E8.cpp). Placeholder names
// throughout.

class Struct_80190E74;

// A whirlpool object (object type 0x56): an object whose mode part is the whirlpool
class Struct_801935E8 : public Struct_80027A14 {
public:
    Struct_801935E8(const Struct_80026CAC& h);
    virtual ~Struct_801935E8();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    // Keeps its starting scale
    virtual void fn_vt0C();
    virtual void fn_vt10();
    // 0x80193824
    virtual unsigned int fn_vt44() { return 0x56; }

    // The whirlpool part
    Struct_80190E74* fn_80193724() const;

    /* 0x70 */ Struct_80007C74 unk70;  // the scale it started with
    /* 0x7C */ Struct_80009A94<int> unk7C;
};

// The whirlpool part of a whirlpool object
inline Struct_80190E74* fn_whirlpool(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    return static_cast<Struct_801935E8*>(o)->fn_80193724();
}

#endif
