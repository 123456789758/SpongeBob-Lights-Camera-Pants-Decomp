#ifndef ENGINE_UNK_80053288_H
#define ENGINE_UNK_80053288_H

#include "engine/camera/unk_80052830.h"

// The camera's path mode (unk_800533E0.cpp): the camera rides along a path, sliding along it to
// keep the objects it tracks at a distance, or as the right stick pushes it. Placeholder names
// throughout.

// What a path mode is made from
struct Struct_800533E0 {
    int unk0;
    // The path's name
    const char* unk4;
    // The distance it keeps from the objects, and the least and most
    float unk8;
    float unkC;
    float unk10;
    // How long it takes to catch the objects up, and how fast it slides
    float unk14;
    float unk18;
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
    virtual ~Struct_80053500() {}
    virtual void fn_vt2C(float dt);
    // Sets a property ("Spline", "SetSplineSmooth", the distances, "TargetLerpTime" or
    // "SlideSpeed") from text
    virtual bool fn_vt38(const char* name, const char* value);

    // The path's name, and the path
    Struct_8009A2A8 unk74;
    Struct_80026CAC unk78;
    // Where on the path it is
    float unk7C;
    // The distance it keeps from the objects, and the least and most
    float unk80;
    float unk84;
    float unk88;
    // How fast it's sliding along the path, how long it takes to catch the objects up, and how
    // fast it slides
    float unk8C;
    float unk90;
    float unk94;
};

Struct_8004CF80* fn_800533E0(Struct_80023FF8* camera, Struct_80024768* data);

#endif
