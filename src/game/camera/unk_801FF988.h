#ifndef GAME_UNK_801FF988_H
#define GAME_UNK_801FF988_H

#include "engine/camera/unk_8004CF80.h"
#include "engine/files/unk_80063AFC.h"
#include "game/camera/unk_80200FD0.h"
#include "game/minigames/boatingschool/floorit/unk_80201614.h"

// The camera mode that follows a camera track (unk_801FF988.cpp); the tracks are in unk_80200FD0.
// The names are made up.

// What a track camera mode is made from
struct Struct_801FF988_Data {
    /* 0x00 */ int unk0;
    /* 0x04 */ const char* unk4;  // the track
    /* 0x08 */ Struct_80007C74 unk8;
    /* 0x14 */ Struct_80007C74 unk14;
    /* 0x20 */ bool unk20;
    /* 0x21 */ bool unk21;
    /* 0x24 */ int unk24;
};

// A camera moving along a track
class Struct_801FF988 : public Struct_8004CF80, public Struct_8006C9A0 {
public:
    // NON-MATCHING: first draft
    Struct_801FF988() {
        unk88 = 0.0f;
        unk8C = false;
        unk94.x = unk94.y = unk94.z = 0.0f;
        unkA0.x = unkA0.y = unkA0.z = 0.0f;
        unkAE = false;
        unkB0 = 0;
        unk84 = 0;
        unk90 = 1.0f;
        unkAC = false;
        unkB4 = "";
    }
    virtual ~Struct_801FF988();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt18();

    // Loads a track and starts using it, and lets go of it
    bool fn_801FFB98(const char* name);
    void fn_801FFC54();
    // Goes back to the track's start
    void fn_80200570();
    // Tells the scripts it has finished
    void fn_802005AC();

    /* 0x84 */ Struct_80201490* unk84;
    /* 0x88 */ float unk88;            // the time along it
    /* 0x8C */ bool unk8C;             // whether it's playing
    /* 0x90 */ float unk90;            // the speed
    /* 0x94 */ Struct_80007C74 unk94;  // how far the camera is from the track
    /* 0xA0 */ Struct_80007C74 unkA0;  // how it's turned from it (degrees)
    /* 0xAC */ bool unkAC;             // whether it was just moved
    /* 0xAD */ bool unkAD;             // whether it starts playing when loaded
    /* 0xAE */ bool unkAE;             // whether it loops
    /* 0xB0 */ int unkB0;              // what it does with the camera's target
    /* 0xB4 */ Struct_8009A2A8 unkB4;  // the track's name
};

#endif
