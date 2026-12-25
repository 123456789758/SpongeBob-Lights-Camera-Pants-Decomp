#ifndef GAME_UNK_80104D88_H
#define GAME_UNK_80104D88_H

#include "engine/objects/unk_80021BB0.h"
#include "game/util/unk_80104D88_Matrix.h"

// Flippin' Out: The kitchen's bench (unk_80104D88.cpp): the part of the bench that keeps its
// places, throws the food between them and tells the script, what it's made from, and its scripts'
// functions. Placeholder names throughout.

class gmThread;
class gmMachine;
class Struct_80031DC8;
class Struct_801090C0;

// What a bench is made from: two kinds of food (the one thrown to be caught, and the one flipped),
// the pairs of names and the places the food comes from. Its data's own part comes after what
// every object's has.
struct Struct_80104E6C_Block {
    // The food's model, and what it does
    /* 0x00 */ const char* unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    // How fast it spins (in degrees; radians once read)
    /* 0x18 */ float unk18;
    // What catching it scores
    /* 0x1C */ int unk1C;
};

struct Struct_80104E6C_Data : public Struct_80022270 {
    /* 0x60 */ Struct_80024768* unk60;
    /* 0x64 */ Struct_80104E6C_Block unk64;
    /* 0x84 */ Struct_80104E6C_Block unk84;
    /* 0xA4 */ const char* unkA4;
    /* 0xA8 */ const char* unkA8;
    /* 0xAC */ const char* unkAC;
    /* 0xB0 */ float unkB0;
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8;
    /* 0xBC */ float unkBC;
    /* 0xC0 */ const char* unkC0[6];
};

// A place on the bench: whether it's free, whether the food on it can be flipped, where it is,
// and the food on it
struct Struct_80104D88_Slot {
    Struct_80104D88_Slot() {
        unk0 = true;
        unk1 = false;
        unk10.fn_identity();
        unk50 = 0;
    }
    /* 0x00 */ bool unk0;
    /* 0x01 */ bool unk1;
    /* 0x10 */ Struct_80104D88_Matrix unk10;
    /* 0x50 */ struct Struct_80105F8C* unk50;
};

// A piece of food on its way: where it starts and ends, how fast it goes, how long it's been
// going and how long it takes, how high it arcs, how it spins, and who's to catch it
struct Struct_80105F8C {
    Struct_80105F8C() {
        unk0 = (Struct_80021F3C*)0;
        unk1C.x = 0.0f;
        unk1C.y = 0.0f;
        unk1C.z = 0.0f;
        unk28 = 0.0f;
        unk34 = 0.0f;
        unk38 = 1.0f;
        unk3C = (Struct_80021F3C*)0;
        unk40 = 0;
        unk44 = false;
        unk48 = 0;
        unk2C = 1.0f;
        unk30 = 1.0f;
        unk4C = 0xFF;
    }
    // Its object's handle
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ Struct_80007C74 unk4;
    /* 0x10 */ Struct_80007C74 unk10;
    /* 0x1C */ Struct_80007C74 unk1C;
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    // How far round it's spun, and how fast
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    // The character's handle it's to be caught by
    /* 0x3C */ Struct_80026CAC unk3C;
    // The place it came from, whether it has been caught, its kind (0, 1 or 2) and how opaque it is
    /* 0x40 */ int unk40;
    /* 0x44 */ bool unk44;
    /* 0x48 */ int unk48;
    /* 0x4C */ int unk4C;
};

// The bench's part (made by fn_80104E6C): its six places (three each side), the food on them
// and flying between them, and the two characters it's played by
class Struct_80104D88 : public Struct_8002CE84 {
public:
    Struct_80104D88() : Struct_8002CE84(0, 4, 0) {
        unkC8 = 1.0f;
        unk28 = false;
        unk29 = false;
        unk120 = 0;
        unk124 = 0;
        unk130 = false;
    }
    virtual ~Struct_80104D88();
    virtual void fn_vt0C();
    virtual bool fn_vt14();
    virtual void fn_vt18();
    virtual void fn_vt2C(float dt);

    // The object it's a part of
    Struct_80021F3C* fn_object() const { return Struct_80023F8C::unk4; }
    // Whether a place is free, and letting go of the food on one that isn't
    bool fn_isFree(int side, int lane) {
        if (lane < 0 || lane > 2) {
            return false;
        }
        if (side < 0 || side > 1) {
            return false;
        }
        if (side == 1) {
            lane += 3;
        }
        return unkB0[lane]->unk0;
    }
    void fn_clear(int side, int lane) {
        if (lane < 0 || lane > 2) {
            return;
        }
        if (side < 0 || side > 1) {
            return;
        }
        if (side == 1) {
            lane += 3;
        }
        if (!unkB0[lane]->unk0) {
            unkB0[lane]->unk0 = true;
            unkB0[lane]->unk1 = false;
            delete unkB0[lane]->unk50;
            unkB0[lane]->unk50 = 0;
        }
    }
    // Sets which handle is the side's character, and the name of the side's
    void fn_801056B8(const Struct_80026CAC& h, int side);
    Struct_8009A2A8 fn_801056DC(int side);
    // Finds a place on the side with food to flip (the lane, and the food's kind)
    bool fn_80105760(int side, int* lane, int* type);
    // Catches or flips the food on a place: 0 caught, 1 nothing to catch, 2 flipped, 3 nothing to
    // flip, 4 not a place (what it scores goes in score)
    int fn_80105880(int side, int lane, bool catching, int* score);
    // Puts a new piece of food on a place
    bool fn_80105F8C(int type, int side, int lane);
    // Where a place is
    Struct_80104D88_Matrix fn_801061EC(int side, int lane);
    // The handle of the character on the other side
    Struct_80026CAC fn_801062B0(int side);
    // Moves the food on a place on, the food being thrown, caught, dropped, and the trail
    void fn_801062D0(float dt);
    void fn_80106CF0(float dt);
    void fn_80107578(float dt);
    void fn_80107BBC(float dt);
    void fn_80107F28();
    void fn_80107FBC(float dt);
    void fn_80108240();

    // Whether it's on, and whether it's paused
    /* 0x28 */ bool unk28;
    /* 0x29 */ bool unk29;
    // The characters' handles
    /* 0x2C */ Struct_80026CAC unk2C[2];
    // The two kinds of food
    /* 0x34 */ Struct_80104E6C_Block unk34[2];
    /* 0x74 */ const char* unk74;
    /* 0x78 */ const char* unk78[2];
    // The food flying between the characters, thrown at the customers, and dropped
    /* 0x80 */ Struct_80009A94<Struct_80105F8C*> unk80;
    /* 0x90 */ Struct_80009A94<Struct_80105F8C*> unk90;
    /* 0xA0 */ Struct_80009A94<Struct_80105F8C*> unkA0;
    /* 0xB0 */ Struct_80104D88_Slot* unkB0[6];
    // How fast the food goes
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    // The names of the objects the places are at
    /* 0xDC */ const char* unkDC[6];
    /* 0xF4 */ Struct_80007C74 unkF4;
    // The customers' handles and where they are
    /* 0x100 */ Struct_80009A94<Struct_80026CAC> unk100;
    /* 0x110 */ Struct_80009A94<Struct_80007C74> unk110;
    /* 0x120 */ int unk120;
    /* 0x124 */ int unk124;
    /* 0x128 */ float unk128;
    /* 0x12C */ float unk12C;
    /* 0x130 */ bool unk130;
};

// Makes the part for o from its data
Struct_8002CE84* fn_80104E6C(Struct_80021F3C* o, Struct_80022270* data);

// The scripts' functions of the bench
int fn_80108418(gmThread* a_thread);
int fn_8010857C(gmThread* a_thread);
int fn_801086B8(gmThread* a_thread);

#endif
