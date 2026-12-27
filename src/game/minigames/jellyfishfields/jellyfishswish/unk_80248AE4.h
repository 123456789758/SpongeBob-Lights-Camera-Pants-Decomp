#ifndef GAME_UNK_80248AE4_H
#define GAME_UNK_80248AE4_H

#include "engine/objects/unk_80021BB0.h"

// Jellyfish Swish: The mode part of the jellyfish manager (unk_80248AE4.cpp), which keeps the
// jellyfish and throws the caught ones into the bins, and its scripts' functions. The names are
// made up.

struct Struct_80024768;
class Struct_80248828;
class gmMachine;
class gmThread;

// What the manager is made from: only what's read is named
struct Struct_80248B68_Data : public Struct_80022270 {
    /* 0x60 */ Struct_80024768* unk60;
    /* 0x64 */ float unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
    /* 0x70 */ float unk70;
};

// A jellyfish: its object, who caught it, the score it's worth, and its flight to a bin
struct Struct_80249CA4 {
    Struct_80249CA4() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
        unk10 = 0.0f;
        unk14 = 0.0f;
        unk18 = 0.0f;
        unk1C.z = unk1C.y = unk1C.x = 0.0f;
        unk28.z = unk28.y = unk28.x = 0.0f;
    }

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ Struct_80026CAC unk4;
    /* 0x08 */ int unk8;
    // 0 swimming, 1 caught, 2 slung, 3 binned
    /* 0x0C */ int unkC;
    // The flight: the time left, how long it takes, how high it goes, from where and to where
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ Struct_80007C74 unk1C;
    /* 0x28 */ Struct_80007C74 unk28;
};

// A bin: the player object it belongs to
struct Struct_8024A360 {
    // 0x8024A360
    Struct_8024A360() {
        unk0 = 0;
    }
    /* 0x00 */ Struct_80026CAC unk0;
};

// The manager's part
class Struct_80248AE4 : public Struct_8002CE84 {
public:
    Struct_80248AE4() : Struct_8002CE84(0, 4, 0) { unk28 = 0; }
    virtual ~Struct_80248AE4();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    // Adds a player's bin
    void fn_80248CFC(const Struct_80026CAC& h);
    // Flies the slung jellyfish to their bins
    void fn_80248D48(float dt);
    // Catches the swimming jellyfish within radius of pos for catcher
    void fn_8024904C(float radius, const Struct_80007C74* pos, Struct_80021F3C* catcher);
    // Whether o holds a jellyfish
    bool fn_80249238(Struct_80021F3C* o);
    // Slings the jellyfish o holds
    void fn_802492B0(Struct_80021F3C* o);
    // A swimming jellyfish, at random (0 if none)
    Struct_80021F3C* fn_802493A0();
    // Whether a jellyfish is swimming
    bool fn_80249478(Struct_80021F3C* o);
    // Calls the manager's, a jellyfish's and a player's script functions
    void fn_802494BC(const char* name, Struct_80021F3C* catcher, int score);
    void fn_802497BC(Struct_80021F3C* o, const char* name);
    void fn_802499E8(Struct_80021F3C* o, const char* name, Struct_80021F3C* catcher);

    /* 0x28 */ int unk28;
    /* 0x2C */ Struct_8024A360 unk2C[4];
    // How long a slung jellyfish flies and how high, give or take
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;
    /* 0x44 */ float unk44;
    /* 0x48 */ float unk48;
    /* 0x4C */ Struct_80009A94<Struct_80249CA4*> unk4C;
};

// Makes the manager's part from its data
Struct_80248AE4* fn_80248B68(Struct_80248828* o, Struct_80248B68_Data* data);
// The scripts' functions
int fn_80249CA4(gmThread* a_thread);
int fn_80249E54(gmThread* a_thread);
int fn_80249FD4(gmThread* a_thread);
// Registers them
void fn_8024A240(gmMachine* a_machine);

#endif
