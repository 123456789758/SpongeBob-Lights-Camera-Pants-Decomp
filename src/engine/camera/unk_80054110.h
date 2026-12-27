#ifndef ENGINE_UNK_80054110_H
#define ENGINE_UNK_80054110_H

#include "engine/camera/unk_80053288.h"

// The camera's chase mode (unk_800541AC.cpp): it stays behind the object it tracks, the way the
// object faces, backing off as the object speeds up. Placeholder names throughout.

// What a chase mode is made from
struct Struct_800541AC {
    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
};

class Struct_8005428C : public Struct_8004CF80 {
public:
    Struct_8005428C() {
        unk78 = 0.0f;
        unk7C = 1.0f;
        unk80 = 3.0f;
        unk84 = 1.0f;
        unk88 = 1.5f;
        unk74 = false;
    }
    // 0x80054E54
    virtual ~Struct_8005428C() {}
    virtual void fn_vt2C(float dt);
    virtual int fn_vt38(const char* name, const char* value);

    // Whether it goes the way the camera faces (not the object)
    /* 0x74 */ bool unk74;
    // How much the object's speed adds to the distance
    /* 0x78 */ float unk78;
    // How long it takes to catch up
    /* 0x7C */ float unk7C;
    // How far behind it stays
    /* 0x80 */ float unk80;
    // How far above the object it looks, and how far above it it stays
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
};

Struct_8004CF80* fn_800541AC(Struct_80023FF8* camera, Struct_80024768* data);

#endif
