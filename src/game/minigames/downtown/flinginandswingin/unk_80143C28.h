#ifndef GAME_UNK_80143C28_H
#define GAME_UNK_80143C28_H

#include "game/minigames/downtown/flinginandswingin/unk_8013B844.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/world/unk_8005C3B0.h"

// Flingin' & Swingin': The connection of the two players (unk_80143C28.cpp): it's the line they
// both hang from, it swings it like a pendulum when a player pulls, and it runs the pair through
// its states (a state machine runs it). Placeholder names throughout.

// The object the connection is a part of, defined in unk_80143C28.cpp's objects (local declaration
// until those units are drafted): how the line swings (how it speeds up, slows down and where it
// stops), how long a respawn waits, and the names of the objects it reads the box it keeps in from
class Struct_80143C28_Object : public Struct_80021F3C {
public:
    /* 0x70 */ char unk70[0x14];
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ float unkB0;
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8;
    /* 0xBC */ float unkBC;
    /* 0xC0 */ float unkC0;
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ const char* unkE8;
    /* 0xEC */ char unkEC[8];
    /* 0xF4 */ float unkF4;
    /* 0xF8 */ const char* unkF8;
    /* 0xFC */ const char* unkFC;
    /* 0x100 */ Struct_80026CAC unk100;
};

// The line the two players hang from: it swings between them, remembers who holds which anchor, and
// moves the players through the states
class Struct_80143C28 : public Struct_8002CE84, public Struct_80125D00 {
public:
    Struct_80143C28();
    virtual ~Struct_80143C28();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on, and releases it
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();
    // Goes to the state with that name, and tells the script
    virtual void fn_vt0C(const Struct_8009A2A8& name, bool b, float delay);

    // The object it's a part of
    Struct_80143C28_Object* fn_object() const {
        return static_cast<Struct_80143C28_Object*>(Struct_80023F8C::unk4);
    }
    // The handle to a player's object (0 the first, 1 the second)
    Struct_80026CAC& fn_handle(int i) {
        return i == 0 ? unk54 : unk58;
    }

    // The camera
    Struct_80023FF8* fn_camera() const {
        return static_cast<Struct_80023FF8*>(fn_getObject(unk64));
    }
    // Forgets the push and the swing it had
    void fn_resetSwing() {
        unk70 = 0.0f;
        unk74 = 0.0f;
        unk78 = 0.0f;
        unk7C = false;
        unk7D = true;
        unk90 = false;
        unk94 = 0.0f;
        unkA4 = 0.01f;
        unkA8 = 0.0f;
        unkAC = 0.0f;
        unkBC = 0.0f;
    }
    // Whether it's been drawn lately (false once it hasn't been for some steps)
    bool fn_seen() {
        Struct_80042090* part = fn_object()->unk38;
        int frame = fn_object()->unk50->unk8;
        if (part->unk30 == frame - 1 || part->unk30 == frame || !part->unk2C_80) {
            unk48 = 0;
            return true;
        }
        if (unk48 < 5) {
            unk48++;
            return true;
        }
        unk48 = 0;
        return false;
    }

    // Calls the script's function (On...) of its object, with up to two objects
    void fn_80144CA0(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b, bool delay);
    // Makes o the object of player i
    void fn_80144F84(int i, Struct_80021F3C* o);
    // Where the line ends for player i
    Struct_80007C74 fn_80144FC4(int i);
    // Which player o is (0 or 1), the object of player i and its part
    int fn_80145238(Struct_80021F3C* o);
    Struct_80021F3C* fn_80145268(int i);
    Struct_8013B844* fn_801452B4(int i);
    inline Struct_8013B844* fn_part(int i);
    // Sets where the players push (the stick)
    void fn_80145314(const float* stick);
    // A player takes hold of an anchor, and lets go of it
    void fn_80145328(Struct_80021F3C* player);
    void fn_80145750(Struct_80021F3C* player);
    // Starts the swing from the anchor o's player goes to
    void fn_80145C4C(Struct_80021F3C* o);
    // Whether the swing is where it was to go
    bool fn_80145D24();
    // The angle the line must have to point from the anchor held to the one h is
    float fn_80145D58(const Struct_80026CAC& h);
    // Which way the line points
    Struct_80007C74 fn_80146000();
    // Whether the stick is pushed far enough
    bool fn_80146198(const float* v);
    // The length of the line's half
    float fn_801461F0();
    // The box's corners
    Struct_80007C74 fn_801461F8();
    Struct_80007C74 fn_80146214();
    // Whether a slingshot is on, and starts one for player n
    bool fn_80146230();
    void fn_80146238(int n);
    // Whether it hangs straight down
    bool fn_8014638C();
    // Resets the wait, and whether it's over (1.0 or 0.0)
    void fn_801463B0();
    float fn_801463C0();
    // Where the line's middle is
    Struct_80007C74 fn_80146474();
    // The distance from the middle to the first player's end, with the line's reach
    float fn_801464C0();
    // Sets the swing up for the player that takes hold (flips the line when it's the other side)
    void fn_80146660(int i);
    void fn_80146968(int i);
    // The swing's physics
    void fn_80146BE8(float dt);
    void fn_80147260();
    void fn_80147914(float dt);
    void fn_80147B10(float dt);
    void fn_80147E14(float dt);
    // The effects of braking
    void fn_80147F58(float dt);

    // The states
    void fn_801482D8();
    void fn_801482DC(float dt);
    void fn_801482E0();
    void fn_80148410(float dt);
    void fn_80148414();
    void fn_80148ADC(float dt);
    void fn_80148B64();
    void fn_80148C28(float dt);
    void fn_80148C2C();
    void fn_80148D5C();
    void fn_80148DB4(float dt);
    void fn_801491A4();
    void fn_801491A8(float dt);
    void fn_801491AC();
    void fn_80149214();
    void fn_8014926C(float dt);
    void fn_801498B8();
    void fn_80149958();
    void fn_8014995C(float dt);
    void fn_80149CF8();
    void fn_80149DCC();
    void fn_80149E24(float dt);

    /* 0x44 */ bool unk44;
    /* 0x48 */ int unk48;
    /* 0x4C */ bool unk4C;
    /* 0x50 */ int unk50;
    // The players' objects
    /* 0x54 */ Struct_80026CAC unk54;
    /* 0x58 */ Struct_80026CAC unk58;
    /* 0x5C */ Struct_80026CAC unk5C;
    /* 0x60 */ Struct_80026CAC unk60;
    // The camera
    /* 0x64 */ Struct_80026CAC unk64;
    // What the players push with (the stick)
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
    // How long it's been pushed, and the direction it was
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    /* 0x7C */ bool unk7C;
    /* 0x7D */ bool unk7D;
    // How long it's still taken for the same push
    /* 0x80 */ Struct_8013B844_Wait unk80;
    /* 0x8C */ float unk8C;
    /* 0x90 */ bool unk90;
    // The angle it's to swing to
    /* 0x94 */ float unk94;
    // The velocity it flies with when it's loose
    /* 0x98 */ Struct_80007C74 unk98;
    // How fast it swings (an angle a second), the last two, and the angle
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ bool unkB0;
    /* 0xB1 */ bool unkB1;
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8;
    /* 0xBC */ float unkBC;
    /* 0xC0 */ bool unkC0;
    /* 0xC1 */ bool unkC1;
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ bool unkC8;
    // Where the line was when the state was entered
    /* 0xCC */ Struct_80007C74 unkCC;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ int unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ bool unkE8;
    /* 0xE9 */ bool unkE9;
    /* 0xEC */ Struct_80026CAC unkEC;
    /* 0xF0 */ Struct_8013B844_Wait unkF0;
    // The braking effect
    /* 0xFC */ Struct_800477D4* unkFC;
    /* 0x100 */ bool unk100;
    /* 0x104 */ float unk104;
    /* 0x108 */ float unk108;
    /* 0x10C */ float unk10C;
    /* 0x110 */ bool unk110;
    // The box the line stays in
    /* 0x114 */ Struct_80007C74 unk114;
    /* 0x120 */ Struct_80007C74 unk120;
    /* 0x12C */ bool unk12C;
    /* 0x130 */ int unk130;
};

// Registers the script's functions of the connection
void fn_8014A830(gmMachine* a_machine);
// Makes the connection object's part
Struct_8002CE84* fn_8014495C(Struct_80021F3C* o, Struct_80022270* data);

#endif
