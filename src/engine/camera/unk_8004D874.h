#ifndef ENGINE_UNK_8004D874_H
#define ENGINE_UNK_8004D874_H

#include "engine/camera/unk_8004CF80.h"

// The camera's boss mode (unk_8004D874.cpp). Placeholder names throughout.

// What a boss mode is made from
struct Struct_8004D874_Data {
    /* 0x00 */ int unk0;
    // How long the target and the camera take to catch up
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    // How far the camera stays from the target, and how high
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    // How fast it turns towards the boss (degrees a second)
    /* 0x14 */ float unk14;
    // The boss's name
    /* 0x18 */ const char* unk18;
    // How high above the boss it looks
    /* 0x1C */ float unk1C;
    // How far the stick turns it across (degrees) and how long that takes, and the same up and down
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    // Whether the stick's up and down is followed (not added up), and whether it's inverted
    /* 0x30 */ bool unk30;
    /* 0x31 */ unsigned char unk31;
};

// The boss mode: it follows the object the camera tracks from behind, turning to keep a boss (found
// by name) in front, and the stick swings it across and up and down
class Struct_8004DA30 : public Struct_8004CF80 {
public:
    Struct_8004DA30() {
        unk74 = 1.0f;
        unk78 = 1.0f;
        unk7C = 3.0f;
        unk80 = 1.5f;
        unkA8 = false;
        unkAC = 0.0f;
        unk84 = 60.0f;
        unk88.x = 1.0f;
        unk88.y = 0.0f;
        unk88.z = 0.0f;
        unkB0 = 0.0f;
        unkB4 = 0.0f;
        unkB8 = 0.0f;
        unkBC = 0.3f;
        unkC0 = 0.0f;
        unkC4 = 0.3f;
        unkC8 = false;
        unkC9 = false;
    }
    virtual ~Struct_8004DA30();
    virtual void fn_vt2C(float dt);
    // Sets a property from text (false if it has no such property)
    virtual int fn_vt38(const char* name, const char* value);

    // How long the target and the camera take to catch up
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    // How far the camera stays from the target, how high, and how fast it turns
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    // The way the camera faces (across)
    /* 0x88 */ Struct_80007C74 unk88;
    // The boss: its name, a handle to it, where it was last seen, and whether it's been seen
    /* 0x94 */ Struct_8009A2A8 unk94;
    /* 0x98 */ Struct_80026CAC unk98;
    /* 0x9C */ Struct_80007C74 unk9C;
    /* 0xA8 */ bool unkA8;
    // How high above the boss it looks
    /* 0xAC */ float unkAC;
    // The stick, across and up and down (smoothed)
    /* 0xB0 */ float unkB0;
    /* 0xB4 */ float unkB4;
    // How far the stick turns it across and how long that takes, and the same up and down
    /* 0xB8 */ float unkB8;
    /* 0xBC */ float unkBC;
    /* 0xC0 */ float unkC0;
    /* 0xC4 */ float unkC4;
    // Whether the stick's up and down is added up, and whether it's inverted
    /* 0xC8 */ bool unkC8;
    /* 0xC9 */ bool unkC9;
};

// Makes a boss mode for the camera
Struct_8004CF80* fn_8004D874(Struct_80023FF8* camera, Struct_80024768* data);

#endif
