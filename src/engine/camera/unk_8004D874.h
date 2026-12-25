#ifndef ENGINE_UNK_8004D874_H
#define ENGINE_UNK_8004D874_H

#include "engine/camera/unk_8004CF80.h"

// The camera's boss mode (unk_8004D874.cpp). Placeholder names throughout.

// What a boss mode is made from
struct Struct_8004D874_Data {
    int unk0;
    // How long the target and the camera take to catch up
    float unk4;
    float unk8;
    // How far the camera stays from the target, and how high
    float unkC;
    float unk10;
    // How fast it turns towards the boss (degrees a second)
    float unk14;
    // The boss's name
    const char* unk18;
    // How high above the boss it looks
    float unk1C;
    // How far the stick turns it across (degrees) and how long that takes, and the same up and down
    float unk20;
    float unk24;
    float unk28;
    float unk2C;
    // Whether the stick's up and down is followed (not added up), and whether it's inverted
    bool unk30;
    bool unk31;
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
    virtual bool fn_vt38(const char* name, const char* value);

    // How long the target and the camera take to catch up
    float unk74;
    float unk78;
    // How far the camera stays from the target, how high, and how fast it turns
    float unk7C;
    float unk80;
    float unk84;
    // The way the camera faces (across)
    Struct_80007C74 unk88;
    // The boss: its name, a handle to it, where it was last seen, and whether it's been seen
    Struct_8009A2A8 unk94;
    Struct_80026CAC unk98;
    Struct_80007C74 unk9C;
    bool unkA8;
    // How high above the boss it looks
    float unkAC;
    // The stick, across and up and down (smoothed)
    float unkB0;
    float unkB4;
    // How far the stick turns it across and how long that takes, and the same up and down
    float unkB8;
    float unkBC;
    float unkC0;
    float unkC4;
    // Whether the stick's up and down is added up, and whether it's inverted
    bool unkC8;
    bool unkC9;
};

// Makes a boss mode for the camera
Struct_8004CF80* fn_8004D874(Struct_80023FF8* camera, Struct_80024768* data);

#endif
