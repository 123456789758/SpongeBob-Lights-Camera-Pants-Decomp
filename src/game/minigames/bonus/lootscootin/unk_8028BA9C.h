#ifndef GAME_UNK_8028BA9C_H
#define GAME_UNK_8028BA9C_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/animation/unk_8001C9D4.h"

// Loot Scootin': The claw's mode part (unk_8028BA9C.cpp): the hook that picks a player up and drops
// them in the sea. Placeholder names throughout.

class Struct_80263950;
class Struct_80027BDC;
class gmMachine;

// What the claw's object data gives it
struct Struct_8028BA9C_Params {
    /* 0x00 */ float unk0;  // how fast it moves
    /* 0x04 */ float unk4;  // how close it has to come to grab, and how fast it follows
    /* 0x08 */ float unk8;  // the shortest and longest it waits
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;          // how far in front of the player it aims
    /* 0x1C */ float unk1C;          // how far around it things are knocked down
    /* 0x20 */ const char* unk20;    // the drop points' name prefix
    /* 0x24 */ const char* unk24;    // the animation set
    /* 0x28 */ const char* unk28;    // the manager object
    /* 0x2C */ const char* unk2C;    // the path it comes back along
};

struct Struct_8028BD00_Data : public Struct_800278BC {
    /* 0x6C */ char unk6C[0xC];
    /* 0x78 */ Struct_8028BA9C_Params unk78;
};

// The claw: the mode part that chases a player, lifts them and drops them
class Struct_8028BA9C : public Struct_8002CE84 {
public:
    Struct_8028BA9C();
    virtual ~Struct_8028BA9C();
    // Releases it
    virtual void fn_vt0C();
    // Sets it up
    virtual bool fn_vt14();
    virtual void fn_vt18();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);

    // The object it's a part of
    // NON-MATCHING: first draft
    Struct_80021F3C* fn_owner() const { return Struct_80023F8C::unk4; }

    Struct_80021F3C* fn_8028C38C();
    void fn_8028C3C4();
    Struct_80263950* fn_8028C424();
    void fn_8028C49C();
    bool fn_8028C4F8();
    static void fn_8028C630(void* data);
    static void fn_8028C770(void* data, Struct_8001C9D4* s, const char* event);
    void fn_8028C838();
    Struct_80007C74 fn_8028C860();
    void fn_8028C87C();
    void fn_8028C8C4();
    void fn_8028C998();
    // Changes what it's doing (0 gone, 1 waiting, 2 chasing, 3 lifting, 4 carrying, 5 moving on,
    // 6 dropping, 7 leaving)
    void fn_8028CAA8(int state, bool force);
    void fn_8028CC98(const Struct_80007C74* delta);
    void fn_8028CE88(float dt);
    Struct_80007C74 fn_8028D008();
    void fn_8028D1BC(float dt);
    void fn_8028DBFC(const Struct_80026CAC& h);
    bool fn_8028DD6C(float dt);
    bool fn_8028DF68(float dt, float speed);
    void fn_8028E320(const Struct_80007C74& delta);
    void fn_8028E3B4();
    void fn_8028E7D4(float dt);
    void fn_8028E7D8();
    void fn_8028E89C(float dt);
    void fn_8028EC0C();
    void fn_8028EE18(float dt);
    void fn_8028F14C(float dt);
    void fn_8028F150();
    void fn_8028F1F0(float dt);
    void fn_8028F2AC();
    void fn_8028F2EC(float dt);
    Struct_80021F3C* fn_8028F470();
    Struct_80027BDC* fn_8028F514();

    /* 0x028 */ Struct_80026CAC unk28;  // the player it's after
    /* 0x02C */ int unk2C;              // what it's doing
    /* 0x030 */ int unk30;
    /* 0x034 */ float unk34;  // the closest it's come
    /* 0x038 */ float unk38;  // the most it can turn
    /* 0x03C */ Struct_80007C74 unk3C;  // where the player hangs
    /* 0x048 */ float unk48;            // how far along the path it is
    /* 0x04C */ Struct_80007C74 unk4C;  // where it's going
    /* 0x058 */ unsigned int unk58;     // the drops left
    /* 0x05C */ Struct_80007C74 unk5C;  // the way it's heading
    /* 0x068 */ Struct_80007C74 unk68;  // how far it moved this frame
    /* 0x074 */ Struct_80007C74 unk74;  // its velocity
    /* 0x080 */ float unk80;            // how fast it's closing in
    /* 0x084 */ Struct_80026CAC unk84;  // the player it's grabbing
    /* 0x088 */ float unk88;            // how long it's been doing this
    /* 0x08C */ float unk8C;            // how long it's been over the sea side
    /* 0x090 */ float unk90;
    /* 0x094 */ float unk94;  // how long before it turns about
    /* 0x098 */ bool unk98;   // rising
    /* 0x099 */ bool unk99;   // holding the player
    /* 0x09A */ bool unk9A;
    /* 0x09C */ Struct_80026CAC unk9C;  // the hook's bone object
    /* 0x0A0 */ float unkA0;            // how much faster the stack makes it
    /* 0x0A4 */ bool unkA4;
    /* 0x0A8 */ float unkA8;  // how long it chases
    /* 0x0AC */ Struct_80007C74 unkAC;  // where it started
    /* 0x0B8 */ Struct_8001C9D4 unkB8[8];
    /* 0x238 */ int unk238;  // the grabbing animation
    /* 0x23C */ Struct_8001CAB8 unk23C;
    /* 0x314 */ Struct_8028BA9C_Params unk314;
    /* 0x344 */ Struct_80009A94<Struct_80026CAC> unk344;  // the drop points
    /* 0x354 */ Struct_80026CAC unk354;
    /* 0x358 */ Struct_80026CAC unk358;
};

// Makes o's claw part
Struct_8002CE84* fn_8028BD00(Struct_80021F3C* o, Struct_8028BD00_Data* data);
// Adds the claw's script functions (there are none)
void fn_8028F8C0(gmMachine* a_machine);
// Whether the player h is a handle to can be grabbed
bool fn_8028F5B8(const Struct_80026CAC* h, Struct_8028BA9C* claw);
// How far the player is from the claw, counting what's ahead as nearer
float fn_8028F630(const Struct_80026CAC* h, Struct_8028BA9C* claw);

// 0x8028F8E4
// The best of list: of those filter allows, the one whose score is better than the others'
// (a second copy, for a position, is at 0x8028F9EC)
template <class T, class A, class B>
T fn_8028F8E4(const Struct_80009A94<T>& list, A a, float (*score)(const T*, A),
              bool (*better)(const float*, const float*), bool (*filter)(const T*, B), B b,
              float* bestScore)
{
    T best;
    float bestValue;
    for (unsigned int i = 0; i < list.unk4; i++) {
        T v = list[i];
        if (filter == 0 || filter(&v, b)) {
            float value = score(&v, a);
            if (best.unk0 == 0 || better(&value, &bestValue)) {
                best = v;
                bestValue = value;
            }
        }
    }
    if (best.unk0 != 0 && bestScore != 0) {
        *bestScore = bestValue;
    }
    return best;
}

#endif
