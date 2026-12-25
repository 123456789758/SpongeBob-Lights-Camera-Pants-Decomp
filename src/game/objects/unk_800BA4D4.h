#ifndef GAME_UNK_800BA4D4_H
#define GAME_UNK_800BA4D4_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/text/unk_800A14C0.h"
#include "engine/unk_types.h"

// Wind, and the streaks of rain it blows: an object that holds a wind (a direction and speed) and
// draws streaks in it, with the part that keeps and draws them. The names are made up.

class gmThread;
class gmMachine;
struct RpAtomic;

// A streak of rain: how long it's lived, how long it lives (and one over that), the points along it
// (the newest first) and its colour
struct Struct_800BB0F0_Streak {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ Struct_80007C74* unk10;
    /* 0x14 */ RwRGBA unk14;
    /* 0x18 */ int unk18;
};

// A drop of rain: where it is and how fast it's moving, how long it's lived, how long it lives (and
// one over that), how big it is, how it's turned and how fast it turns
struct Struct_800BB8A0_Drop {
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
};

// A doubly linked list of streaks or drops, kept on the engine's heap: the links come after the
// entry (at 0x1C for a streak, 0x30 for a drop). All of it is inline.
template <class T>
struct Struct_800BAB28_List {
    struct Node : public T {
        /* +0x00 */ Node* unkPrev;
        /* +0x04 */ Node* unkNext;
    };

    Struct_800BAB28_List() {
        // NON-MATCHING: first draft
        unk4 = 0;
        unk0 = 0;
    }
    ~Struct_800BAB28_List() {
        // NON-MATCHING: first draft
        fn_clear();
    }

    // Goes through the entries (it stays on 0 at the end)
    struct Iterator {
        Iterator(Node* n) : unk0(n) {}  // NON-MATCHING: first draft

        void fn_next() {
            // NON-MATCHING: first draft
            if (unk0 != 0) {
                unk0 = unk0->unkNext;
            }
        }
        void fn_prev() {
            // NON-MATCHING: first draft
            if (unk0 != 0) {
                unk0 = unk0->unkPrev;
            }
        }
        Node* operator->() const { return unk0; }  // NON-MATCHING: first draft

        /* 0x00 */ Node* unk0;
    };

    // How many entries it has
    unsigned int fn_count() const {
        // NON-MATCHING: first draft
        unsigned int count = 0;
        for (Node* n = unk0; n != 0; n = n->unkNext) {
            count++;
        }
        return count;
    }
    // Adds an entry at the end (for the caller to fill in)
    Node* fn_add() {
        // NON-MATCHING: first draft
        Node* n = new (fn_800959F4(sizeof(Node), 0)) Node;
        if (unk4 == 0) {
            unk4 = n;
            unk0 = n;
            n->unkNext = 0;
            n->unkPrev = 0;
        } else {
            unk4->unkNext = n;
            n->unkPrev = unk4;
            n->unkNext = 0;
            unk4 = n;
        }
        return n;
    }
    // Takes an entry out and frees it, and moves the iterator on to the one after it
    void fn_erase(Iterator& it) {
        // NON-MATCHING: first draft
        Node* n = it.unk0;
        if (n != 0) {
            it.fn_next();
            if (n->unkPrev != 0) {
                n->unkPrev->unkNext = n->unkNext;
            }
            if (n->unkNext != 0) {
                n->unkNext->unkPrev = n->unkPrev;
            }
            if (unk0 == n) {
                unk0 = n->unkNext;
            }
            if (unk4 == n) {
                unk4 = n->unkPrev;
            }
            fn_80095A24(n);
        }
    }
    // Frees every entry
    void fn_clear() {
        // NON-MATCHING: first draft
        for (Node* n = unk0; n != 0;) {
            Node* next = n->unkNext;
            fn_80095A24(n);
            n = next;
        }
        unk4 = 0;
        unk0 = 0;
    }

    // The first entry and the last
    /* 0x00 */ Node* unk0;
    /* 0x04 */ Node* unk4;
};

// The wind's settings (from the object's data)
struct Struct_800BA4D4_Settings {
    // How wide, high and long the space the rain falls in is
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    // The direction the wind blows in
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ float unk18;
    // How strong it is at its weakest and strongest
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    // Whether its direction shifts about, and whether it gusts
    /* 0x24 */ bool unk24;
    /* 0x25 */ bool unk25;
    // The streaks: how long one lives and how long there is between them (each with how much it
    // varies), how many points one has (at least, and how many more), and their colour and how
    // much that varies (the alphas are kept apart in the data)
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ int unk38;
    /* 0x3C */ int unk3C;
    /* 0x40 */ RwRGBA unk40;
    /* 0x44 */ int unk44;
    /* 0x48 */ RwRGBA unk48;
    /* 0x4C */ int unk4C;
    // The drops: the name of their texture, how long one lives and how big it is (each with how
    // much it varies), how often they come (0 for none, up to 1), how many come at a time, how high
    // up they start, their colour and alpha, and how they're blended
    /* 0x50 */ const char* unk50;
    /* 0x54 */ float unk54;
    /* 0x58 */ float unk58;
    /* 0x5C */ float unk5C;
    /* 0x60 */ float unk60;
    /* 0x64 */ float unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
    /* 0x70 */ RwRGBA unk70;
    /* 0x74 */ int unk74;
    /* 0x78 */ int unk78;
    /* 0x7C */ int unk7C;
};

// What the wind object is made from
struct Struct_800BA4D4_Data : public Struct_80022270 {
    /* 0x60 */ Struct_800BA4D4_Settings unk60;
};

// An object that holds a wind: the direction it blows in and how hard, and the settings of the
// streaks and drops of rain it blows
class Struct_800BA4D4 : public Struct_80021F3C {
public:
    Struct_800BA4D4(const Struct_80026CAC& h);
    virtual ~Struct_800BA4D4();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // Finds the texture the drops are drawn with
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();

    // Moves the wind about a bit (and works out the wind in the world's space)
    void fn_800BA69C();
    // Where a streak starts (somewhere around the camera's player, along the wind) with spread
    void fn_800BAD24(Struct_80007C74* out, float a, float b, float c);

    // The wind in its own space, and in the world's
    /* 0x70 */ Struct_80007C74 unk70;
    /* 0x7C */ Struct_80007C74 unk7C;
    /* 0x88 */ Struct_800BA4D4_Settings unk88;
};

// The wind object's part: the lists of streaks and drops, which it makes, steps and draws
class Struct_800BAB28 : public Struct_80042090 {
public:
    Struct_800BAB28() : Struct_80042090(0, 0x10) {
        // NON-MATCHING: first draft
    }
    virtual ~Struct_800BAB28();
    virtual void fn_vt0C();
    // Gets it ready to draw: steps the wind and the streaks and drops, and draws them
    virtual bool fn_vt44();

    // Makes streaks, ages and moves them
    void fn_800BB0F0();
    // Draws the streaks
    void fn_800BB60C();
    // Makes drops, ages and moves them
    void fn_800BB8A0();
    // Draws the drops
    void fn_800BBEF0();

    /* 0x3C */ Struct_800BA4D4* unk3C;
    // The streaks, and how long until the next one
    /* 0x40 */ Struct_800BAB28_List<Struct_800BB0F0_Streak> unk40;
    /* 0x48 */ float unk48;
    // The texture the drops are drawn with
    /* 0x4C */ int* unk4C;
    // The drops, how long until the next lot, and how many there are
    /* 0x50 */ Struct_800BAB28_List<Struct_800BB8A0_Drop> unk50;
    /* 0x58 */ float unk58;
    /* 0x5C */ int unk5C;
};

// Makes the wind object's part, with no streaks or drops yet
Struct_800BAB28* fn_800BAB28(Struct_800BA4D4* o, int x);

// Registers the functions for objects
void fn_800BCC20(gmMachine* a_machine);
// The scripts' functions (SetWind and GetWind of the particle follower and of the wind)
int fn_800BC330(gmThread* a_thread);
int fn_800BC9D0(gmThread* a_thread);

struct gmFunctionEntry;
extern gmFunctionEntry lbl_803971F0[];

#endif
