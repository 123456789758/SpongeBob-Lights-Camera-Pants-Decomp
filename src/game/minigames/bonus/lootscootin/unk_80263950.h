#ifndef GAME_UNK_80263950_H
#define GAME_UNK_80263950_H

// Loot Scootin': The ingot carrier's behaviour part (unk_80263950.cpp): a character that loads gold
// ingots, balances the stack on his head and puts them in a chest. The names are made up.

#include "game/players/unk_800BE874.h"
#include "engine/objects/parts/unk_80032EE0.h"

class Struct_802AA670;
class Struct_8028FAF4;

// The numbers and names the part's data adds to the characters' ones
struct Struct_80263950_Params {
    /* 0x00 */ float unk0;  // how fast the loading animation plays
    /* 0x04 */ float unk4;  // the most the stack leans by itself
    /* 0x08 */ float unk8;  // and how fast it does
    /* 0x0C */ float unkC;  // how long a computer player waits at the start, at least
    /* 0x10 */ float unk10;  // and at most
    /* 0x14 */ float unk14;  // how much an ingot turns with the lean
    /* 0x18 */ float unk18;  // the base force on the stack
    /* 0x1C */ int unk1C;    // the most ingots
    /* 0x20 */ float unk20;  // how much the lean pushes him
    /* 0x24 */ float unk24;  // the space between ingots
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;  // the most force on the stack
    /* 0x44 */ const char* unk44;  // what an ingot is made from
    /* 0x48 */ const char* unk48;
    /* 0x4C */ const char* unk4C;
    /* 0x50 */ const char* unk50;
    /* 0x54 */ const char* unk54;
    /* 0x58 */ const char* unk58;  // the chest's name
};

struct Struct_80263950_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ Struct_80263950_Params unkC4;
};

// The stack of ingots on his head
struct Struct_80263950_Stack {
    // NON-MATCHING: first draft
    Struct_80263950_Stack() {
        unk4 = 0;
        unk8 = 0.0f;
        unkC = 0.0f;
        unk10 = Struct_80007C74(0.0f, -1.0f, 0.0f);
        unk0 = 0;
    }

    /* 0x00 */ int unk0;    // how far it leans, in steps
    /* 0x04 */ int unk4;    // how many are on it
    /* 0x08 */ float unk8;  // how far it leans
    /* 0x0C */ float unkC;
    /* 0x10 */ Struct_80007C74 unk10;  // the way they're pulled
    /* 0x1C */ Struct_80009A94<Struct_80026CAC> unk1C;
};

class Struct_80263950 : public Struct_800BE874 {
public:
    Struct_80263950();
    virtual ~Struct_80263950();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();
    virtual Struct_8001C9D4* fn_vt54(int* count);
    // Names its animations
    virtual void fn_vt58();

    Struct_800331EC* fn_mover() const {
        // NON-MATCHING: first draft
        return static_cast<Struct_800331EC*>(fn_object()->unk28);
    }
    // Whether animation a is the one playing
    bool fn_isPlaying(const int& a) const {
        // NON-MATCHING: first draft
        return unk684 && unk680 == a;
    }
    // Changes what it's doing (0 playing, 1 scripted, 2 loading, 3 unloading, 4 dropping)
    void fn_setState(int state) {
        // NON-MATCHING: first draft
        if (unk39C == state) {
            return;
        }
        Struct_800331EC* mover = fn_mover();
        switch (unk39C) {
        case 0:
            mover->fn_vt12C();
            mover->fn_vt54(0);
            break;
        case 1:
            mover->fn_vt64(0x409);
            mover->fn_vt98(0.0f);
            mover->fn_vt54(0);
            break;
        case 4:
            unk6D0.unk0 = 0;
            break;
        }
        switch (state) {
        case 1:
            mover->fn_vt64(0x400);
            mover->fn_vt98(unk3A0[6].unk0 != 0 ? unk3A0[6].unk0->unk14 : 0.0f);
            mover->fn_vt54(0);
            break;
        case 2:
            unk6C0 = -100.0f;
            fn_80267ADC(1);
            unk6CC = false;
            break;
        case 3:
            fn_80267B24(10);
            break;
        }
        unk39C = state;
    }

    // Reads the times ingots are let go from the animations
    void fn_80263EF4();
    // Forgets the objects that weren't seen this frame
    void fn_80264048();
    void fn_8026433C(Struct_80021F3C* o);
    // A step of playing
    void fn_8026435C(float dt);
    // Walks by the pad
    void fn_8026443C(float dt);
    // The load button
    void fn_80264BAC(bool pressed);
    // Switches the slow turning walk on and off
    void fn_80264D20(float dt, bool on);
    // Changes the collision box, and moves out of walls
    void fn_802651A0(bool on);
    void fn_80265464();
    void fn_802654C0(float dt);
    // Picks the animation
    void fn_802656E0(float dt, Struct_800331EC* mover, Struct_8001DA18* model);
    // Leans the stack
    void fn_80265B8C(float dt);
    // Puts the ingots up the stack
    void fn_80266238();
    // Throws the ingots out
    void fn_80266AF8();
    // Loses the stack (falling under it if fallen), leaning the way dir
    void fn_80266BFC(bool fallen, const Struct_80007C74* dir);
    // Puts one more ingot on the stack
    void fn_80266F28();
    // A step of loading, of unloading and of dropping
    void fn_80267040(float dt);
    void fn_8026737C(float dt);
    void fn_802674F8(float dt);
    // Waits for another ingot
    void fn_80267890(float dt);
    void fn_80267ADC(int step);
    void fn_80267B24(int anim);
    // Plays by itself
    void fn_80267B44(float dt);
    void fn_80267C10(float dt);
    // Whether it's in the chest's zone
    bool fn_80267D58();
    Struct_80007C74 fn_80267DF4();
    // The chest
    Struct_80021F3C* fn_80267E18();
    Struct_80021F3C* fn_80267EBC() const;
    Struct_8028FAF4* fn_80267EC4();
    Struct_80007C74 fn_80267F6C();
    // A point above the chest
    Struct_80007C74 fn_80268008();
    float fn_80268114();
    bool fn_80268140() const;
    bool fn_80268154() const;
    // Knocks the stack over from point, calling the script's event
    void fn_80268178(const Struct_80007C74* point, const char* event);
    void fn_80268334(const Struct_80021F3C* from);
    bool fn_80268394(const Struct_80021F3C& from);
    void fn_8026839C();
    void fn_802683EC(const Struct_80026CAC* by, float t);
    // Between his hands
    Struct_80007C74 fn_8026859C();
    float fn_8026868C() const;
    // How fast he can walk, and how much the stack slows him
    float fn_802686A4();
    float fn_8026871C();
    void fn_80268944(float dt);

    /* 0x39C */ int unk39C;  // what it's doing
    /* 0x3A0 */ Struct_8001C9D4 unk3A0[14];
    /* 0x640 */ bool unk640;
    /* 0x644 */ float unk644;
    /* 0x648 */ int unk648;  // the step of loading
    /* 0x64C */ bool unk64C;  // whether it's in a load zone
    /* 0x650 */ Struct_80263950_Stack unk650;
    /* 0x67C */ int unk67C;
    /* 0x680 */ int unk680;  // the animation playing once
    /* 0x684 */ bool unk684;
    /* 0x685 */ char unk685[3];
    /* 0x688 */ bool unk688;
    /* 0x68C */ float unk68C;  // its time
    /* 0x690 */ Struct_80009A94<Struct_80026CAC> unk690;
    /* 0x6A0 */ Struct_80009A94<Struct_80026CAC> unk6A0;
    /* 0x6B0 */ Struct_80007C74 unk6B0;  // the velocity
    /* 0x6BC */ float unk6BC;
    /* 0x6C0 */ float unk6C0;
    /* 0x6C4 */ float unk6C4;
    /* 0x6C8 */ float unk6C8;  // the time
    /* 0x6CC */ bool unk6CC;
    /* 0x6D0 */ Struct_80026CAC unk6D0;  // who knocked it over
    /* 0x6D4 */ Struct_80026CAC unk6D4;
    /* 0x6D8 */ bool unk6D8;  // whether a hook is carrying it
    /* 0x6D9 */ bool unk6D9;
    /* 0x6DC */ int unk6DC;
    /* 0x6E0 */ Struct_80026CAC unk6E0;  // the chest
    /* 0x6E4 */ float unk6E4;
    /* 0x6E8 */ float unk6E8;
    /* 0x6EC */ bool unk6EC;
    /* 0x6F0 */ Struct_802AA670* unk6F0;  // what plays it when no pad does
    /* 0x6F4 */ float unk6F4;  // the times in the animations when ingots are let go
    /* 0x6F8 */ float unk6F8;
    /* 0x6FC */ float unk6FC;
    /* 0x700 */ float unk700;
    /* 0x704 */ float unk704;
    /* 0x708 */ float unk708;
    /* 0x70C */ float unk70C;  // how fast the stack leans by itself
    /* 0x710 */ unsigned int unk710;
    /* 0x714 */ bool unk714;
    /* 0x715 */ bool unk715;
    /* 0x718 */ Struct_80263950_Params unk718;
};

// Makes the part for o from its data
Struct_80263950* fn_80263B94(Struct_80021F3C* o, Struct_80263950_Data* data);

#endif
