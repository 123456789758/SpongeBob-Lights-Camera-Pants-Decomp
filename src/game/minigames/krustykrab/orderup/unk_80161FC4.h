#ifndef GAME_UNK_80161FC4_H
#define GAME_UNK_80161FC4_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/util/unk_8009A140.h"

// Order Up: The food manager (unk_80161FC4.cpp): the orders it makes up, the trays and the food on
// them, the three places the trays are put in and the spindle the finished ones go on. The names
// are made up.

class gmMachine;
struct Struct_8015CDE4_Point;

// An order: how many burgers, fries and drinks, the seat it was made for and the customer who
// made it
struct Struct_80165060_Order {
    // (inlined wherever it's used; it has no address of its own)
    Struct_80165060_Order() {
        // NON-MATCHING: first draft
        unkC = 0;
        unk10 = (Struct_80021F3C*)0;
        unk0[0] = 0;
        unk0[1] = 0;
        unk0[2] = 0;
    }
    // (inlined wherever it's used; it has no address of its own)
    Struct_80165060_Order(const Struct_80165060_Order& o) {
        // NON-MATCHING: first draft
        unk0[0] = o.unk0[0];
        unk0[1] = o.unk0[1];
        unk0[2] = o.unk0[2];
        unkC = o.unkC;
        unk10 = o.unk10;
    }
    // How many of food kind k
    // (inlined wherever it's used; it has no address of its own)
    int fn_count(int k) const {
        // NON-MATCHING: first draft
        return unk0[k];
    }

    // How many of each kind of food (0 burger, 1 fries, 2 drink)
    /* 0x00 */ int unk0[3];
    /* 0x0C */ int unkC;
    /* 0x10 */ Struct_80026CAC unk10;
};

// A piece of food on a tray: the object, and which food it is
struct Struct_80161FC4_Item {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ int unk4;
};

// A tray: what's on it (as an order is), the object it is, and the food on it
class Struct_80161FC4 : public Struct_80165060_Order {
public:
    // (inlined wherever it's used; it has no address of its own)
    Struct_80161FC4() {
        // NON-MATCHING: first draft
        unk0[0] = 0;
        unk0[1] = 0;
        unk0[2] = 0;
        unk14 = (Struct_80021F3C*)0;
    }
    // (inlined wherever it's used; it has no address of its own)
    ~Struct_80161FC4() {
        // NON-MATCHING: first draft
    }
    // 0 if it's the same as the order, -1 if there's no order, -2 if it's for another place, -3 if
    // the food isn't the same
    int fn_80161FC4(const Struct_80165060_Order* order) const;
    // Puts it away: its object, and the list of what's on it
    void fn_8016203C();
    // Puts the food on it (one more of kind)
    void fn_801620D0(Struct_80021F3C* food, int kind);
    // Takes the last food off it
    Struct_80026CAC fn_801622DC(int* kind);

    /* 0x14 */ Struct_80026CAC unk14;
    /* 0x18 */ Struct_80009A94<Struct_80161FC4_Item> unk18;
};

// A place a tray stands in: the tray, the order for it, where it is, and whether it's taken
struct Struct_8016275C_Slot {
    // (inlined wherever it's used; it has no address of its own)
    Struct_8016275C_Slot() {
        // NON-MATCHING: first draft
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
        unk10 = 0;
        unk14 = 0;
        unk18 = false;
        unk19 = false;
    }

    /* 0x00 */ Struct_80161FC4* unk0;
    /* 0x04 */ Struct_80026CAC unk4;
    /* 0x08 */ Struct_8015CDE4_Point* unk8;
    // 0 empty, 1 being filled, 2 waiting for its order
    /* 0x0C */ int unkC;
    /* 0x10 */ Struct_80165060_Order* unk10;
    // Which place it is
    /* 0x14 */ int unk14;
    /* 0x18 */ bool unk18;
    /* 0x19 */ bool unk19;
};

// The trays a waiter or the spindle holds: where it is, how far apart they go, how many it holds
// and the trays on it
struct Struct_801623B0 {
    // (inlined wherever it's used; it has no address of its own)
    // NON-MATCHING: first draft
    Struct_801623B0() {
        unk0 = 0;
        unk4 = 0.0f;
        unk8 = 0;
    }
    // (inlined wherever it's used; it has no address of its own)
    // NON-MATCHING: first draft
    ~Struct_801623B0() {}
    // Drops them all
    void fn_801623B0();
    // Puts a tray on, and takes the top one off
    void fn_801624C4(Struct_80161FC4* tray);
    Struct_80161FC4* fn_801626C4();

    /* 0x00 */ Struct_8015CDE4_Point* unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ Struct_80009A94<Struct_80161FC4*> unkC;
};

// A link in the list of orders
struct Struct_8016275C_Node {
    /* 0x00 */ Struct_80165060_Order* unk0;
    /* 0x04 */ Struct_8016275C_Node* unk4;
    /* 0x08 */ Struct_8016275C_Node* unk8;
};

// The list of orders
struct Struct_8016275C_List {
    // (inlined wherever they're used; they have no address of their own)
    Struct_8016275C_List() {
        unk4 = 0;
        unk0 = 0;
    }
    ~Struct_8016275C_List() {
        Struct_8016275C_Node* n = unk0;
        while (n != 0) {
            Struct_8016275C_Node* next = n->unk8;
            fn_80095A24(n);
            n = next;
        }
        unk4 = 0;
        unk0 = 0;
    }
    // How many orders there are
    unsigned int fn_count() const {
        unsigned int count = 0;
        for (Struct_8016275C_Node* n = unk0; n != 0; n = n->unk8) {
            count++;
        }
        return count;
    }
    // Puts an order at the end
    void fn_add(Struct_80165060_Order* order) {
        Struct_8016275C_Node* n = (Struct_8016275C_Node*)fn_800959F4(sizeof(Struct_8016275C_Node), 0);
        n->unk0 = order;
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
    // Takes the first one off
    void fn_removeFirst() {
        if (unk4 == 0) {
            return;
        }
        if (unk4 == unk0) {
            fn_80095A24(unk4);
            unk0 = 0;
            unk4 = 0;
        } else {
            Struct_8016275C_Node* n = unk0;
            unk0 = n->unk8;
            unk0->unk4 = 0;
            fn_80095A24(n);
        }
    }

    /* 0x00 */ Struct_8016275C_Node* unk0;
    /* 0x04 */ Struct_8016275C_Node* unk4;
};

// What the food manager is made from
struct Struct_8016275C_Data : public Struct_80022270 {
    /* 0x60 */ Struct_80024768* unk60;
    // The spindle: where it is, how far apart it puts the trays, and how many it holds
    /* 0x64 */ const char* unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ int unk6C;
    // The names of the three places for trays
    /* 0x70 */ const char* unk70[3];
    /* 0x7C */ int unk7C;
    /* 0x80 */ int unk80;
    /* 0x84 */ int unk84;
    /* 0x88 */ int unk88;
    // The names of the food objects it makes trays from
    /* 0x8C */ const char* unk8C[3];
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ int unkA4;
    /* 0xA8 */ int unkA8;
    /* 0xAC */ int unkAC;
};

// The food manager's part: three places for trays, the list of orders, the spindle and the score
class Struct_8016275C : public Struct_8002CE84 {
public:
    // (inlined into the maker; it has no address of its own)
    Struct_8016275C() : Struct_8002CE84(0, 4, 0) {
        // NON-MATCHING: first draft
        unk48 = false;
        for (int i = 0; i < 3; i++) {
            unk28[i] = new Struct_8016275C_Slot;
        }
        unk70 = new Struct_801623B0;
        unk60 = 0;
    }
    virtual ~Struct_8016275C();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // Takes the kitchen hand and the 0x4C object it's given as the ones it works with
    void fn_80163070(const Struct_80026CAC* h);
    void fn_80163100(const Struct_80026CAC* h);
    // The names of the objects it works with
    Struct_8009A2A8 fn_80163190();
    Struct_8009A2A8 fn_80163200();
    // Whether tray is the order it's waiting for: if so it goes on the spindle
    bool fn_80163270(Struct_80161FC4* tray);
    // Takes the first order off the list, and tells the script what's next
    void fn_80163668();
    // Whether there's an order, and whether place i can take a tray (and of which order)
    bool fn_80163C08();
    bool fn_80163C34(int i, Struct_80161FC4* tray);
    // Which place the number is (0 if none)
    int fn_80163D98(int n);
    // A free place for a tray, picked at random
    int fn_80163DE8();
    // A new tray for the first order (0 if none)
    Struct_80161FC4* fn_80163F18();
    // Takes the last tray off the spindle
    Struct_80161FC4* fn_80164054();
    // Takes a place's tray (0 if none), and puts one in place i
    Struct_80161FC4* fn_801644F4(int i);
    void fn_80164534(Struct_80161FC4* tray, int i);
    // A free place, picked at random, and given an order
    int fn_801646E0();
    void fn_80164840(int i, const Struct_80026CAC* h);
    void fn_80164914(int i, bool destroy);
    // Wrong tray: tells the script and throws it away
    void fn_80164B0C(Struct_80161FC4* tray);
    // The order a place has, and says it's been seen
    Struct_80165060_Order* fn_80165060(int i, bool seen);
    // The order a place has been given is finished
    void fn_80165120(Struct_80165060_Order* order);
    // Makes up the next order (a copy of the first), and a new one
    Struct_80165060_Order* fn_80165520();
    void fn_801655BC(Struct_80165060_Order* order);
    // Changes the score by n, and tells the script
    void fn_8016570C(int n);

    /* 0x28 */ Struct_8016275C_Slot* unk28[3];
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    // The orders waiting
    /* 0x40 */ Struct_8016275C_List unk40;
    /* 0x48 */ bool unk48;
    /* 0x4C */ const char* unk4C[3];
    /* 0x58 */ Struct_80026CAC unk58[2];
    /* 0x60 */ int unk60;
    /* 0x64 */ int unk64;
    /* 0x68 */ int unk68;
    /* 0x6C */ int unk6C;
    /* 0x70 */ Struct_801623B0* unk70;
    /* 0x74 */ int unk74[3];
    /* 0x80 */ int unk80;
};

// Makes the food manager's part for o from data
Struct_8016275C* fn_80162800(Struct_80021F3C* o, Struct_8016275C_Data* data);

// Gives the manager's functions to the scripts
void fn_80165D14(gmMachine* a_machine);

#endif
