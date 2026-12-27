#ifndef ENGINE_UNK_80053288_H
#define ENGINE_UNK_80053288_H

#include "engine/camera/unk_80052830.h"

// The camera's path mode (unk_800533E0.cpp): the camera rides along a path, sliding along it to
// keep the objects it tracks at a distance, or as the right stick pushes it. Placeholder names
// throughout.

// What a path mode is made from
struct Struct_800533E0 {
    /* 0x00 */ int unk0;
    // The path's name
    /* 0x04 */ const char* unk4;
    // The distance it keeps from the objects, and the least and most
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    // How long it takes to catch the objects up, and how fast it slides
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
};

class Struct_80053500 : public Struct_8004CF80 {
public:
    Struct_80053500() : unk74() {
        unk80 = 3.0f;
        unk84 = 1.0f;
        unk88 = 4.0f;
        unk8C = 0.0f;
        unk90 = 0.1f;
        unk94 = 5.0f;
    }
    // 0x80054110
    virtual ~Struct_80053500() {}
    // Sets the distance it keeps from the objects, and the least and most
    void fn_setDistances(float want, float min, float max) {
        unk80 = want;
        unk84 = min;
        unk88 = max;
    }
    virtual void fn_vt2C(float dt);
    // Sets a property ("Spline", "SetSplineSmooth", the distances, "TargetLerpTime" or
    // "SlideSpeed") from text
    virtual int fn_vt38(const char* name, const char* value);

    // The path's name, and the path
    /* 0x74 */ Struct_8009A2A8 unk74;
    /* 0x78 */ Struct_80026CAC unk78;
    // Where on the path it is
    /* 0x7C */ float unk7C;
    // The distance it keeps from the objects, and the least and most
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    // How fast it's sliding along the path, how long it takes to catch the objects up, and how
    // fast it slides
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
};

Struct_8004CF80* fn_800533E0(Struct_80023FF8* camera, Struct_80024768* data);

#endif
