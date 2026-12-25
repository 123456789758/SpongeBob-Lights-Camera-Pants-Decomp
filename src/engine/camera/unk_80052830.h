#ifndef ENGINE_UNK_80052830_H
#define ENGINE_UNK_80052830_H

#include "engine/camera/unk_80052338.h"

// The camera's track mode (unk_800528B8.cpp): it slides along its view to keep the objects it
// tracks in front of it, at a set distance or far enough back to fit them all in. Placeholder names
// throughout.

// What a track mode is made from
struct Struct_800528B8 {
    int unk0;
    // How long it takes to catch the objects up, how far back it stays, and how far above them it
    // looks
    float unk4;
    float unk8;
    float unkC;
    // How much of the view the objects are to fill (0 or less for a set distance)
    float unk10;
    // An offset to the camera's position
    Struct_80007C74 unk14;
    // How long the camera takes to catch up
    float unk20;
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
    virtual ~Struct_80052A08() {}
    virtual void fn_vt2C(float dt);
    // Sets a property from text
    virtual bool fn_vt38(const char* name, const char* value);

    // The way it looks, and how far along that its plane is
    Struct_80007C74 unk74;
    float unk80;
    float unk84;
    float unk88;
    float unk8C;
    float unk90;
    Struct_80007C74 unk94;
    float unkA0;
};

Struct_8004CF80* fn_800528B8(Struct_80023FF8* camera, Struct_80024768* data);

#endif
