#ifndef ENGINE_UNK_80052830_H
#define ENGINE_UNK_80052830_H

#include "engine/camera/unk_80052338.h"

// The camera's track mode (unk_800528B8.cpp): it slides along its view to keep the objects it
// tracks in front of it, at a set distance or far enough back to fit them all in. Placeholder names
// throughout.

// What a track mode is made from
struct Struct_800528B8 {
    /* 0x00 */ int unk0;
    // How long it takes to catch the objects up, how far back it stays, and how far above them it
    // looks
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    // How much of the view the objects are to fill (0 or less for a set distance)
    /* 0x10 */ float unk10;
    // An offset to the camera's position
    /* 0x14 */ Struct_80007C74 unk14;
    // How long the camera takes to catch up
    /* 0x20 */ float unk20;
};

class Struct_80052A08 : public Struct_8004CF80 {
public:
    Struct_80052A08() {
        unk84 = 1.0f;
        unkA0 = 0.0f;
        unk88 = -1.0f;
        unk8C = 0.0f;
        unk74.x = 1.0f;
        unk74.y = 0.0f;
        unk74.z = 0.0f;
        unk80 = 0.0f;
        unk90 = -1.0f;
        unk94.z = 0.0f;
        unk94.y = 0.0f;
        unk94.x = 0.0f;
    }
    // 0x80053358
    virtual ~Struct_80052A08() {}
    virtual void fn_vt2C(float dt);
    // Sets a property from text
    virtual int fn_vt38(const char* name, const char* value);

    // The way it looks, and how far along that its plane is
    /* 0x74 */ Struct_80007C74 unk74;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ Struct_80007C74 unk94;
    /* 0xA0 */ float unkA0;
};

Struct_8004CF80* fn_800528B8(Struct_80023FF8* camera, Struct_80024768* data);

#endif
