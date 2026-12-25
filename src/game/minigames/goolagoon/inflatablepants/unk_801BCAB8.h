#ifndef GAME_UNK_801BCAB8_H
#define GAME_UNK_801BCAB8_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/memory/unk_8009597C.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801B9DD4.h"
#include "engine/text/unk_800A14C0.h"
#include "gmThread.h"
#include <math.h>

// Inflatable Pants: The manager's part (unk_801BCAB8.cpp): it scrolls the camera along the course,
// keeps it over the ground, lays out the nets (columns of pieces), bounces and pauses the things in
// the way, and has its script functions. Placeholder names throughout.

class Struct_80023FF8;
class gmMachine;

// Whether the line from p along dir crosses the plane, and how far along
inline bool fn_planeCross(const Struct_8000DCDC& plane, const Struct_80007C74& p,
                          const Struct_80007C74& dir, float* t) {
    // NON-MATCHING: first draft
    float d = fn_dot(plane.unk0, dir);
    if (fabsf(d) < 1.0e-6f) {
        return false;
    }
    *t = -((fn_dot(plane.unk0, p) - plane.unkC) / d);
    return true;
}

// Something in the way that was hit and is still shaking
struct Struct_801BCA70_Shake {
    /* 0x00 */ float unk0;           // how hard it was hit
    /* 0x04 */ float unk4;           // how much longer it shakes
    /* 0x08 */ Struct_80026CAC unk8; // the thing
};

struct Struct_801BCA70_Shake_Node : public Struct_801BCA70_Shake {
    /* 0x0C */ Struct_801BCA70_Shake_Node* unkC;  // the one before
    /* 0x10 */ Struct_801BCA70_Shake_Node* unk10; // the one after
};

// Moves n on to the next (if there is one)
inline void fn_nextShake(Struct_801BCA70_Shake_Node*& n) {
    if (n != 0) {
        n = n->unk10;
    }
}

// The things shaking
struct Struct_801BCA70_Shake_List {
    Struct_801BCA70_Shake_List() { unk0 = unk4 = 0; }
    ~Struct_801BCA70_Shake_List() {
        Struct_801BCA70_Shake_Node* n = unk0;
        while (n != 0) {
            Struct_801BCA70_Shake_Node* next = n->unk10;
            fn_80095A24(n);
            n = next;
        }
        unk0 = unk4 = 0;
    }
    // Unlinks n and frees it
    void fn_remove(Struct_801BCA70_Shake_Node* n) {
        if (n->unkC != 0) {
            n->unkC->unk10 = n->unk10;
        }
        if (n->unk10 != 0) {
            n->unk10->unkC = n->unkC;
        }
        if (unk0 == n) {
            unk0 = n->unk10;
        }
        if (unk4 == n) {
            unk4 = n->unkC;
        }
        fn_80095A24(n);
    }

    /* 0x00 */ Struct_801BCA70_Shake_Node* unk0; // the first
    /* 0x04 */ Struct_801BCA70_Shake_Node* unk4; // the last
};

// Something that bounces off the screen's edge, and how fast it was rising
struct Struct_801BCA70_Bounce {
    Struct_801BCA70_Bounce(const Struct_80026CAC& h, float f) : unk0(h), unk4(f) {}
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ float unk4;
};

// How something was moving when the game stopped
struct Struct_801BCA70_Saved {
    Struct_801BCA70_Saved()
        : unk0(0.0f, 0.0f, 0.0f), unkC(0.0f, 0.0f, 0.0f), unk18(0.0f, 0.0f, 0.0f), unk2C(0) {}

    /* 0x00 */ Struct_80007C74 unk0;  // its acceleration
    /* 0x0C */ Struct_80007C74 unkC;  // its velocity
    /* 0x18 */ Struct_80007C74 unk18; // its spin
    /* 0x24 */ float unk24;           // its animation's speed
    /* 0x28 */ Struct_80026CAC unk28; // the thing
    /* 0x2C */ int unk2C;             // its movement flags
};

// A growable array whose entries are constructed and destroyed
template <class T>
struct Struct_801C0290 {
    // The capacity a first grow starts from
    static unsigned int lbl_804E5D20;

    Struct_801C0290() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    ~Struct_801C0290() { fn_801C0290(); }
    void fn_add(const T& v) {
        if (unk4 >= unk8) {
            fn_801C0334(unk4 + 1, false);
        }
        new (&unk0[unk4]) T(v);
        unk4++;
    }
    void fn_801C0290();
    void fn_801C0334(unsigned int n, bool);

    /* 0x00 */ T* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

template <class T>
unsigned int Struct_801C0290<T>::lbl_804E5D20 = 2;

// 0x801C0290
// Destroys the entries and frees them
template <class T>
void Struct_801C0290<T>::fn_801C0290() {
    if (unk0 != 0) {
        for (unsigned int i = 0; i < unk4; i++) {
            unk0[i].~T();
        }
        operator delete[](unk0);
        unk0 = 0;
    }
    unk8 = 0;
    unk4 = 0;
}

// 0x801C0334
// Grows the capacity to at least n
template <class T>
void Struct_801C0290<T>::fn_801C0334(unsigned int n, bool) {
    // NON-MATCHING: first draft
    if (unk8 < n) {
        unsigned int cap;
        if (unkC != 0) {
            cap = unkC * (n / unkC + 1);
        } else {
            unsigned int v = n + 1;
            if (lbl_804E5D20 > v) {
                v = lbl_804E5D20;
            }
            v--;
            v |= v >> 16;
            v |= v >> 8;
            v |= v >> 4;
            v |= v >> 2;
            v |= v >> 1;
            cap = v + 1;
        }
        T* p = (T*)operator new[](cap * sizeof(T));
        if (unk0 != 0) {
            for (unsigned int i = 0; i < unk4; i++) {
                new (&p[i]) T(unk0[i]);
                unk0[i].~T();
            }
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = cap;
    }
}

// The minigame's data
struct Struct_801BCA70_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x78 - 0x60];
    /* 0x78 */ const char* unk78;  // the nets' piece
    /* 0x7C */ const char* unk7C;  // what a net is made from
    /* 0x80 */ const char* unk80;  // what follows the camera
    /* 0x84 */ float unk84;        // the size of a region
    /* 0x88 */ Struct_80007C74 unk88; // colours
    /* 0x94 */ Struct_80007C74 unk94;
    /* 0xA0 */ Struct_80007C74 unkA0;
    /* 0xAC */ const char* unkAC;  // the camera
    /* 0xB0 */ float unkB0;        // the scroll speed
    /* 0xB4 */ float unkB4;        // where the scrolling stops
    /* 0xB8 */ float unkB8;
    /* 0xBC */ float unkBC;
    /* 0xC0 */ float unkC0;        // where the ground stops changing
    /* 0xC4 */ const char* unkC4;  // the start
    /* 0xC8 */ const char* unkC8;  // the finish
};

class Struct_801BCA70 : public Struct_8002CE84 {
public:
    Struct_801BCA70();
    virtual ~Struct_801BCA70();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Releases it
    virtual void fn_vt0C();
    // Finds the objects it works with
    virtual bool fn_vt14();
    virtual void fn_vt18();

    // The camera (0 if it isn't there)
    Struct_80023FF8* fn_801BCF10();
    // Stops or restarts the game
    void fn_801BD050(bool pause);
    // Stops h, keeping how it was moving
    void fn_801BD2CC(Struct_80026CAC h);
    // Scrolls the camera on by dt
    void fn_801BD574(float dt);
    // Moves what follows the camera, and shows the nets near it
    void fn_801BD7DC(bool force);
    // Which region dx across from the camera is in
    int fn_801BDB98(float dx);
    // Makes a net of count pieces at pos; returns its counter
    Struct_80021F3C* fn_801BDCBC(float height, float gap, const Struct_80007C74* pos, int count,
                                 const char* name);
    // Removes the things in the way that have left the screen, and calls the bouncing ones
    void fn_801BE408();
    // Puts o in the way
    void fn_801BE7B8(Struct_80021F3C* o, bool bounce);
    // Puts a tumbleweed in just past the screen's edge
    void fn_801BE8B4(float height, Struct_80021F3C* o);
    // Steps the shaking things on by dt
    void fn_801BEB7C(float dt);
    // Shakes other
    void fn_801BEC58(float speed, Struct_80021F3C* other);
    // Steps one shake on (false once it's over)
    bool fn_801BEDF0(float dt, Struct_801BCA70_Shake* s);
    // Shows or hides a net
    void fn_801BEEE4(Struct_801BC324_Gate& net, bool show);
    // Shows every net once every player is script-moved
    void fn_801BF0A8();
    // One of the camera's planes (kept for the frame)
    Struct_8000DCDC fn_801BF344(int side);
    // The ground's height at (x, z)
    float fn_801BF47C(float x, float z);
    // Forgets the kept planes
    void fn_801BF520();

    /* 0x28 */ bool unk28;  // whether all the nets are shown
    /* 0x2C */ Struct_80009A94<Struct_801BCA70_Bounce> unk2C;
    /* 0x3C */ Struct_80009A94<Struct_80026CAC> unk3C;  // the things in the way
    /* 0x4C */ Struct_801BCA70_Shake_List unk4C;
    /* 0x54 */ float unk54;  // the scroll speed's multiplier (the characters' too)
    /* 0x58 */ bool unk58;   // whether the game's stopped
    /* 0x5C */ Struct_80009A94<Struct_801BCA70_Saved> unk5C;
    /* 0x6C */ Struct_80009A94<Struct_80026CAC> unk6C;  // the nets' pieces
    /* 0x7C */ Struct_801C0290<Struct_801BC324_Gate> unk7C;  // the nets
    /* 0x8C */ const char* unk8C;  // the nets' piece
    /* 0x90 */ const char* unk90;  // what a net is made from
    /* 0x94 */ const char* unk94;  // what follows the camera
    /* 0x98 */ const char* unk98;  // the camera
    /* 0x9C */ float unk9C;        // the scroll speed
    /* 0xA0 */ float unkA0;        // where the scrolling stops
    /* 0xA4 */ float unkA4;        // the speed across characters are brought up to
    /* 0xA8 */ float unkA8;        // how fast they're brought up to it
    /* 0xAC */ float unkAC;        // where the ground stops changing
    /* 0xB0 */ float unkB0;        // the ground's height past there
    /* 0xB4 */ Struct_80026CAC unkB4;  // the camera
    /* 0xB8 */ float unkB8;        // the camera's height over the ground
    /* 0xBC */ Struct_80026CAC unkBC;  // what follows the camera
    /* 0xC0 */ float unkC0;        // the size of a region
    /* 0xC4 */ RwRGBA unkC4;
    /* 0xC8 */ RwRGBA unkC8;
    /* 0xCC */ RwRGBA unkCC;
    /* 0xD0 */ const char* unkD0;  // the start's name
    /* 0xD4 */ const char* unkD4;  // the finish's name
    /* 0xD8 */ Struct_80026CAC unkD8;  // the start
    /* 0xDC */ Struct_80026CAC unkDC;  // the finish
    /* 0xE0 */ unsigned int unkE0;     // the first net still to come
    /* 0xE4 */ Struct_8000DCDC unkE4[6];  // the camera's planes
};

// Makes the minigame's part for o from its data
Struct_8002CE84* fn_801BCD64(Struct_80021F3C* o, Struct_80022270* data);
// How tall o's collision is (0 if it has none)
float fn_801BE368(Struct_80021F3C* o);
// The name of the i'th net's entry in its counter
Struct_8009A2A8 fn_801BE394(int i);

// Registers the script functions
void fn_801C0260(gmMachine* a_machine);

int fn_801BF588(gmThread* a_thread);
int fn_801BF7D8(gmThread* a_thread);
int fn_801BF90C(gmThread* a_thread);
int fn_801BFACC(gmThread* a_thread);
int fn_801BFC0C(gmThread* a_thread);
int fn_801BFD88(gmThread* a_thread);
int fn_801BFEA8(gmThread* a_thread);
int fn_801BFFB8(gmThread* a_thread);
int fn_801C009C(gmThread* a_thread);

#endif
