#ifndef ENGINE_UNK_8004FA34_H
#define ENGINE_UNK_8004FA34_H

#include "engine/camera/unk_8004EB88.h"
#include "engine/math/unk_80051A6C.h"
#include "engine/math/unk_800521C8.h"

// The camera's follow mode (unk_8004FBA0.cpp): it stays behind the object the camera tracks, kept
// out of walls, turned by the right stick, and swung behind the object on a button.
// Placeholder names throughout.

class Struct_8004FC24 : public Struct_8004CF80 {
public:
    Struct_8004FC24() {
        unkAC = false;
        unkA8 = 0;
    }
    // 0x800522B8
    virtual ~Struct_8004FC24() {}
    virtual void fn_vt2C(float dt);
    // Sets a property ("dist" or "Reset") from text
    virtual int fn_vt38(const char* name, const char* value);

    // Which way the stick last pushed it into a wall, across and up (-1, 0 or 1)
    /* 0x74 */ signed char unk74;
    /* 0x75 */ signed char unk75;
    // Where the object is (smoothed), and where the camera was
    /* 0x78 */ Struct_80007C74 unk78;
    /* 0x84 */ Struct_80007C74 unk84;
    // How fast it turns around the object, and moves up and down
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    // The distance (as a scale) and the one it moves to
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    // The time since the object last moved up, and since it last hit a wall
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    // Which way it swings round when blending (-1 or 1; 0 for not picked yet)
    /* 0xA8 */ int unkA8;
    // Whether it's to start again from behind the object, and whether it's swinging behind it
    /* 0xAC */ bool unkAC;
    /* 0xAD */ bool unkAD;
};

Struct_8004CF80* fn_8004FBA0(Struct_80023FF8* camera, Struct_80024768* data);

#endif
