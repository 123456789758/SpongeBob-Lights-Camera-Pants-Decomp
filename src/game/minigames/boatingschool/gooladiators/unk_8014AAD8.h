#ifndef GAME_UNK_8014AAD8_H
#define GAME_UNK_8014AAD8_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/memory/unk_8009597C.h"
#include <new>

// Goo-ladiators: The pinball table's part (unk_8014AAD8.cpp): it keeps the pinballs and the
// power-ups on the table, drops them, and bounces the pinballs off each other. Placeholder names
// throughout.

class gmMachine;
class Struct_80009DAC;
class Struct_8016B468;

// What the table object (unk_8014DA88.cpp) is made from: the name of the object made for the pinballs, how wide an
// angle they bounce at (in degrees), where they're brought to, how far, and the height they fall to
struct Struct_8014DA88_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ int unk80;
    /* 0x84 */ int unk84;
    /* 0x88 */ Struct_80007C74 unk88;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
};

// A pinball or power-up on the table and the one it landed on (the second may be 0)
struct Struct_8014D960_Pair {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ Struct_80026CAC unk4;
};

// A power-up's place in the list of power-ups on the table (a handle, and the nodes around it)
struct Struct_8014B108_Node {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ Struct_8014B108_Node* unk4;
    /* 0x08 */ Struct_8014B108_Node* unk8;
};

// Moves n on to the node after it
inline void fn_step(Struct_8014B108_Node*& n) {
    if (n != 0) {
        n = n->unk8;
    }
}

// The list of power-ups on the table: the first node and the last
struct Struct_8014B108_List {
    Struct_8014B108_List() {
        unk4 = 0;
        unk0 = 0;
    }
    ~Struct_8014B108_List() {
        for (Struct_8014B108_Node* n = unk0; n != 0;) {
            Struct_8014B108_Node* next = n->unk8;
            fn_80095A24(n);
            n = next;
        }
        unk4 = 0;
        unk0 = 0;
    }
    // Adds a node for h at the end
    void fn_add(Struct_80026CAC h) {
        Struct_8014B108_Node* n = new (fn_800959F4(sizeof(Struct_8014B108_Node), 0)) Struct_8014B108_Node;
        n->unk0 = h;
        if (unk4 == 0) {
            unk4 = n;
            unk0 = n;
            n->unk8 = 0;
            n->unk4 = 0;
        } else {
            unk4->unk8 = n;
            n->unk4 = unk4;
            n->unk8 = 0;
            unk4 = n;
        }
    }
    // Moves n on to the node after it, and takes out (and frees) the one it was
    void fn_erase(Struct_8014B108_Node*& next) {
        Struct_8014B108_Node* n = next;
        if (n == 0) {
            return;
        }
        fn_step(next);
        if (n->unk4 != 0) {
            n->unk4->unk8 = n->unk8;
        }
        if (n->unk8 != 0) {
            n->unk8->unk4 = n->unk4;
        }
        if (unk0 == n) {
            unk0 = n->unk8;
        }
        if (unk4 == n) {
            unk4 = n->unk4;
        }
        fn_80095A24(n);
    }
    // How many nodes there are
    unsigned int fn_count() const {
        unsigned int count = 0;
        for (Struct_8014B108_Node* n = unk0; n != 0; n = n->unk8) {
            count++;
        }
        return count;
    }

    /* 0x00 */ Struct_8014B108_Node* unk0;
    /* 0x04 */ Struct_8014B108_Node* unk4;
};

// The pinball table's part: the pinballs and the power-ups on it, and the script signals for when
// the power-ups have all landed, have all been cleared, and have all dropped away
class Struct_8014AAD8 : public Struct_8002CE84 {
public:
    Struct_8014AAD8();
    virtual ~Struct_8014AAD8();
    // Steps it on by dt: forgets what's gone, drops the pinballs and power-ups that have fallen away
    // and bounces them
    virtual void fn_vt2C(float dt);
    // Switches it on
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // How far from the middle it reaches
    float fn_radius() const { return unk88; }
    // Whether p is within its reach (across the table)
    bool fn_8014AE5C(const Struct_80007C74* p) const;
    // The i'th pinball's object, and its ball part
    Struct_80021F3C* fn_8014AFB8(int i) const;
    Struct_8016B468* fn_8014B014(int i) const;
    // Counts a step, and bounces the pinballs off each other when it's the last
    void fn_8014B4F0();
    void fn_8014B52C();
    // The power-up nearest p
    Struct_80021F3C* fn_8014BB7C(const Struct_80007C74* p) const;
    // The pinball nearest p (or farthest from it), leaving out the one with the handle exclude
    Struct_80021F3C* fn_8014BC34(const Struct_80007C74* p, Struct_80026CAC exclude, bool far) const;
    // Collects the collision objects of the pinballs that can be hit, leaving out exclude
    void fn_8014BDCC(Struct_80009A94<Struct_80009DAC*>* out, Struct_80026CAC exclude) const;
    // Adds a pinball
    void fn_8014BF10(Struct_80021F3C* o);
    // Makes a power-up from the object named for the pinballs, and gives it its target
    bool fn_8014BFA4(Struct_80026CAC h);
    // Makes a power-up of the type (1 force, 2 length) at p
    bool fn_8014C058(const Struct_80007C74* p, int type);
    // Tells every power-up it's been cleared
    void fn_8014C5AC();
    // Lets go of the object with the handle h
    void fn_8014C650(Struct_80026CAC h);
    // Makes the object a (a power-up) drop towards the one b has fallen on (false once it's done)
    bool fn_8014C6B4(Struct_80026CAC a, Struct_80026CAC b);
    // Signals the script when the objects waiting to land have
    void fn_8014C9B0(float dt);

    /* 0x28 */ Struct_80009A94<Struct_80026CAC> unk28;
    /* 0x38 */ Struct_8014B108_List unk38;
    // The objects waiting to land, the ones waiting to be let go of and the pairs falling
    /* 0x40 */ Struct_80009A94<Struct_80026CAC> unk40;
    /* 0x50 */ Struct_80009A94<Struct_80026CAC> unk50;
    /* 0x60 */ Struct_80009A94<Struct_8014D960_Pair> unk60;
    // The name of the object made for the pinballs, how wide an angle they bounce at, and how many
    // steps there have been
    /* 0x70 */ const char* unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ int unk78;
    // Where the pinballs are brought to, and how far they can be from it
    /* 0x7C */ Struct_80007C74 unk7C;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    // How low the objects waiting can go before they're done
    /* 0x90 */ float unk90;
    // Whether it's signalled that they're all cleared, waiting to land, and waiting to drop
    /* 0x94 */ bool unk94;
    /* 0x95 */ bool unk95;
    /* 0x96 */ bool unk96;
    /* 0x98 */ Struct_8006C9A0 unk98;
    /* 0xA8 */ Struct_8006C9A0 unkA8;
    /* 0xB8 */ Struct_8006C9A0 unkB8;
};

// Makes the table's part for o from its data
Struct_8014AAD8* fn_8014ADA0(Struct_80021F3C* o, Struct_8014DA88_Data* data);

// 0x8014DA58
// Makes the table's part in the memory given
inline Struct_8014AAD8* fn_8014DA58(Struct_8014AAD8* p) {
    return new (p) Struct_8014AAD8;
}

// Whether two moving spheres meet: where along each one's move they do (0-1), and 0 if both are
// within it, 1 if not, 2 if they don't touch
int fn_8014C2D4(const Struct_800059D4* p0, const Struct_800059D4* v0, const Struct_800059D4* p1,
                const Struct_800059D4* v1, float* t0, float* t1, float r0, float r1);

// Where a vertical line through p meets the plane of the view (at most 25 above p)
Struct_80007C74 fn_8014CC98(const Struct_80007C74& p);

// Registers the scripts' functions for the table (on the game objects' type)
void fn_8014D930(gmMachine* a_machine);

#endif
