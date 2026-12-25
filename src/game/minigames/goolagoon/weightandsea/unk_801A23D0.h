#ifndef GAME_UNK_801A23D0_H
#define GAME_UNK_801A23D0_H

#include "engine/util/unk_8009A140.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_80007BC8.h"

class gmMachine;
class gmThread;
class Struct_8019D448;

// Weight & Sea: The weight station: the weights that have been registered with it, lying about,
// carried, on the bar or on their way back. Placeholder names throughout.

// One of the weights
struct Struct_801A23A8_Weight {
    Struct_801A23A8_Weight()
    {
        unk0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unk18 = 0.0f;
        unk1C = 0;
        unk20 = 0;
        unk24 = 0;
        unk28 = 0;
        unk2C = -1;
        unk30 = -1;
        unk34 = -1;
        unk38 = 0.0f;
        unk3C = 1.0f;
    }

    /* 0x00 */ Struct_80007C74 unk0;  // how fast it's moving
    /* 0x0C */ Struct_80007C74 unkC;  // where it came from
    /* 0x18 */ float unk18;           // how far along the bar it is
    /* 0x1C */ Struct_80026CAC unk1C;  // its object
    /* 0x20 */ int unk20;              // its size (0 to 2)
    /* 0x24 */ int unk24;  // 0 lying about, 1 carried, 2 on a bar, 3 thrown off, 4 returning
    /* 0x28 */ Struct_80026CAC unk28;  // who has it
    /* 0x2C */ int unk2C;              // the bones it's held by
    /* 0x30 */ int unk30;
    /* 0x34 */ int unk34;
    /* 0x38 */ float unk38;  // how far it's turned while returning
    /* 0x3C */ float unk3C;  // how fast it returns
};

// The weight station's part (its object is of type 0x5F)
class Struct_801A23A8 : public Struct_8002CE84 {
public:
    Struct_801A23A8() : Struct_8002CE84(0, 4, 0) {
        unk3C = 1.0f;
        unk40 = 1.0f;
        unk44 = 0.0f;
        unk58 = 1.0f;
        unk28 = 0;
    }
    virtual ~Struct_801A23A8();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    // The object it's a part of
    Struct_80021F3C* fn_object() const { return Struct_80023F8C::unk4; }

    // Adds a player
    void fn_801A26D8(const Struct_80026CAC& player);
    // Another player at the same lifting machine as o
    Struct_80021F3C* fn_801A2704(Struct_80021F3C* o);
    // Updates the weights
    void fn_801A27E4(float dt);
    // The nearest weight o could pick up
    Struct_80021F3C* fn_801A2944(Struct_80021F3C* o);
    // Gives the weight to o, held by the three bones; puts its size in size
    bool fn_801A2B24(Struct_80021F3C* o, const char* bone0, const char* bone1, const char* bone2,
                     Struct_80021F3C* weight, int* size);
    void fn_801A2C18(Struct_801A23A8_Weight* w, Struct_80021F3C* o, const char* bone0,
                     const char* bone1, const char* bone2);
    // Puts the weight on o's bar, n places along
    void fn_801A2D24(Struct_80021F3C* weight, Struct_80021F3C* o, const char* bone0,
                     const char* bone1, int n);
    // Makes o drop the weight it carries
    Struct_80021F3C* fn_801A2E88(Struct_80021F3C* o);
    // Throws off all the weights on o's bar, or the outermost one by the bone
    void fn_801A2FF0(Struct_80021F3C* o);
    void fn_801A306C(Struct_80021F3C* o, const char* bone);
    // The weight's letter (0 if it isn't one of them)
    unsigned char fn_801A315C(Struct_80021F3C* weight);
    // The weight o has
    Struct_80021F3C* fn_801A31D4(Struct_80021F3C* o);
    // The nearest weight with the letter that's lying about
    Struct_80021F3C* fn_801A3268(unsigned char letter, Struct_80021F3C* o);
    // Move a weight: lying about, carried, on a bar, thrown off and returning
    void fn_801A3424(float dt, Struct_801A23A8_Weight* w, Struct_80021F3C* o);
    void fn_801A3DB0(float dt, Struct_801A23A8_Weight* w, Struct_80021F3C* o);
    void fn_801A4370(float dt, Struct_801A23A8_Weight* w, Struct_80021F3C* o);
    void fn_801A4688(float dt, Struct_801A23A8_Weight* w, Struct_80021F3C* o);
    void fn_801A4C2C(float dt, Struct_801A23A8_Weight* w, Struct_80021F3C* o);
    // Call functions in the object's script
    void fn_801A5070(const char* event, Struct_80021F3C* o);
    void fn_801A5298(const char* event, Struct_80021F3C* o, float value);
    void fn_801A5508(const char* event, Struct_80021F3C* o, Struct_80021F3C* other);

    /* 0x28 */ int unk28;  // how many players
    /* 0x2C */ Struct_80026CAC unk2C[4];
    /* 0x3C */ float unk3C;  // how much of its speed a weight keeps when it bounces
    /* 0x40 */ float unk40;  // how thick a weight is
    /* 0x44 */ float unk44;  // gravity
    /* 0x48 */ float unk48[3];  // how much each size of weight slows the player
    /* 0x54 */ float unk54;  // a weight's radius
    /* 0x58 */ float unk58;  // the slowest and fastest return
    /* 0x5C */ float unk5C;
    /* 0x60 */ float unk60;  // how fast a returned weight falls
    /* 0x64 */ float unk64;  // how fast a weight comes off the bar
    /* 0x68 */ const char* unk68[4];  // the names of the places weights return from
    /* 0x78 */ Struct_80026CAC unk78[4];
    /* 0x88 */ float unk88;  // how near a weight has to be to be picked up
    /* 0x8C */ Struct_80009A94<Struct_801A23A8_Weight*> unk8C;
};

// The station part of o (0 if it isn't a weight station)
inline Struct_801A23A8* fn_getStation(Struct_80021F3C* o) {
    Struct_801A23A8* station = 0;
    if (o != 0 && o->fn_vt44() == 0x5Fu) {
        station = static_cast<Struct_801A23A8*>(o->unk34);
    }
    return station;
}

// Makes the station's part from its data
Struct_8002CE84* fn_801A2490(Struct_80021F3C* o, Struct_80022270* data);

// The script functions that register and unregister a weight
int fn_801A580C(gmThread* a_thread);
int fn_801A5AD4(gmThread* a_thread);
// Registers the weight station's functions
void fn_801A5C40(gmMachine* a_machine);

#endif
