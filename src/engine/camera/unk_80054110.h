#ifndef ENGINE_UNK_80054110_H
#define ENGINE_UNK_80054110_H

#include "engine/camera/unk_80053288.h"

// The camera's chase mode (unk_800541AC.cpp): it stays behind the object it tracks, the way the
// object faces, backing off as the object speeds up. Placeholder names throughout.

// What a chase mode is made from
struct Struct_800541AC {
    int unk0;
    float unk4;
    float unk8;
    float unkC;
    float unk10;
    float unk14;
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
    virtual ~Struct_8005428C() {}
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt38(const char* name, const char* value);

    // Whether it goes the way the camera faces (not the object)
    bool unk74;
    // How much the object's speed adds to the distance
    float unk78;
    // How long it takes to catch up
    float unk7C;
    // How far behind it stays
    float unk80;
    // How far above the object it looks, and how far above it it stays
    float unk84;
    float unk88;
};

Struct_8004CF80* fn_800541AC(Struct_80023FF8* camera, Struct_80024768* data);

#endif
