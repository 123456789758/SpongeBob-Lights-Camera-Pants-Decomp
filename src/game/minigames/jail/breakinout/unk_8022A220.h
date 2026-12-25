#ifndef GAME_UNK_8022A220_H
#define GAME_UNK_8022A220_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/math/unk_80093884.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/memory/unk_8009597C.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/jail/breakinout/unk_802350B4.h"

// Breakin' Out: The mode part of an inmate, who climbs down a bed sheet (unk_8022A220.cpp).
// Placeholder names throughout.

class gmMachine;
class Struct_80225C48;

// One step of a queued move: how long it takes, what it's relative to, where it goes, how it gets
// there, and the script event sent when it's done
struct Struct_8022A220_Step {
    Struct_8022A220_Step() : unk8(0.0f, 0.0f, 0.0f), unk14(0) {}
    Struct_8022A220_Step(float time, const Struct_80026CAC& object, const Struct_80007C74& pos,
                         unsigned int flags, const char* event = 0,
                         const Struct_80026CAC& target = Struct_80026CAC())
        : unk0(time), unk4(object), unk8(pos), unk14(flags), unk18(event), unk1C(target) {}

    /* 0x00 */ float unk0;             // the time it takes
    /* 0x04 */ Struct_80026CAC unk4;   // the object it's relative to
    /* 0x08 */ Struct_80007C74 unk8;   // where it goes
    /* 0x14 */ unsigned int unk14;     // flags
    /* 0x18 */ const char* unk18;      // the event
    /* 0x1C */ Struct_80026CAC unk1C;  // the object the event is about
};

// A step in the queue
struct Struct_8022A220_Node {
    /* 0x00 */ Struct_8022A220_Step unk0;
    /* 0x20 */ Struct_8022A220_Node* unk20;  // the one before
    /* 0x24 */ Struct_8022A220_Node* unk24;  // the one after
};

// The queue of steps
struct Struct_8022A220_List {
    // NON-MATCHING: first draft
    Struct_8022A220_List() { unk0 = unk4 = 0; }
    // NON-MATCHING: first draft
    ~Struct_8022A220_List() { fn_clear(); }

    // Adds a step to the end
    void fn_push(const Struct_8022A220_Step& step) {
        Struct_8022A220_Node* n =
            new (fn_800959F4(sizeof(Struct_8022A220_Node), 0)) Struct_8022A220_Node;
        n->unk0 = step;
        if (unk4 == 0) {
            unk0 = unk4 = n;
            n->unk20 = n->unk24 = 0;
        } else {
            unk4->unk24 = n;
            n->unk20 = unk4;
            n->unk24 = 0;
            unk4 = n;
        }
    }
    // Takes the first step off
    // NON-MATCHING: first draft
    void fn_popFront() {
        if (unk4 != 0) {
            if (unk4 == unk0) {
                fn_80095A24(unk4);
                unk4 = unk0 = 0;
            } else {
                Struct_8022A220_Node* n = unk0;
                unk0 = n->unk24;
                unk0->unk20 = 0;
                fn_80095A24(n);
            }
        }
    }
    void fn_clear() {
        Struct_8022A220_Node* n = unk0;
        while (n != 0) {
            Struct_8022A220_Node* next = n->unk24;
            fn_80095A24(n);
            n = next;
        }
        unk0 = unk4 = 0;
    }
    unsigned int fn_count() const {
        unsigned int count = 0;
        for (Struct_8022A220_Node* n = unk0; n != 0; n = n->unk24) {
            count++;
        }
        return count;
    }

    /* 0x00 */ Struct_8022A220_Node* unk0;  // the first
    /* 0x04 */ Struct_8022A220_Node* unk4;  // the last
};

// The queued moves, and how the first one is going
struct Struct_8022A220_Moves {
    Struct_8022A220_Moves()
        : unk8(0.0f, 0.0f, 0.0f), unk20(0.0f, 0.0f, 0.0f), unk2C(0.0f, 0.0f, 0.0f), unk38(0.0f),
          unk3C(0.0f), unk40(false) {}

    /* 0x00 */ Struct_8022A220_List unk0;
    /* 0x08 */ Struct_80007C74 unk8;   // where the step started
    /* 0x14 */ Struct_80007C74 unk14;  // where it goes
    /* 0x20 */ Struct_80007C74 unk20;  // its velocity
    /* 0x2C */ Struct_80007C74 unk2C;  // the way it turns to face
    /* 0x38 */ float unk38;            // how fast it turns
    /* 0x3C */ float unk3C;            // the time the step has taken
    /* 0x40 */ bool unk40;             // the step is new
};

// The values the mode part takes from its data
struct Struct_8022A220_Params {
    /* 0x00 */ Struct_80007C74 unk0;  // where it sits on the sheet
    /* 0x0C */ Struct_80007C74 unkC;  // how far it jumps off from there
    /* 0x18 */ float unk18;           // the times of its moves
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ const char* unk30;     // the name of the arena
};

// What it's made from
struct Struct_8022A58C_Data {
    /* 0x00 */ char unk0[0x7C];
    /* 0x7C */ Struct_8022A220_Params unk7C;
};

struct Struct_8022A220_Unk114 {
    // NON-MATCHING: first draft
    Struct_8022A220_Unk114()
        : unk0(0), unk4(0.0f), unk8(0.0f), unkC(0.0f), unk10(0.0f), unk14(0.0f), unk18(false),
          unk2C(0) {}
    // NON-MATCHING: first draft
    ~Struct_8022A220_Unk114() {}

    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ bool unk18;
    /* 0x1C */ Struct_80009A94<int> unk1C;
    /* 0x2C */ int unk2C;
};

struct Struct_8022A220_Unk144 {
    // NON-MATCHING: first draft
    Struct_8022A220_Unk144() {
        for (int i = 0; i < 7; i++) {
            unk0[i] = 0.0f;
        }
        unk1C = 3.4028235e38f;
        unk20 = 0.0f;
        unk24 = false;
    }

    /* 0x00 */ float unk0[7];
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ bool unk24;
};

// A matrix, copied as a block
struct Struct_8022A220_Matrix {
    /* 0x00 */ RwMatrix unk0;
} __attribute__((aligned(16)));

// Climbs its object down a bed sheet: it jumps onto it, falls, and walks to where it's collected
class Struct_8022A220 : public Struct_8002CE84 {
public:
    Struct_8022A220();
    virtual ~Struct_8022A220();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    // The object it moves
    Struct_80021F3C* fn_owner() { return Struct_80023F8C::unk4; }
    // Cleans m up and sets the object's frame to it
    inline void fn_setMatrix(RwMatrix* m);
    // Takes the object off its parent
    void fn_detach() {
        if (fn_owner()->fn_80022E30()->fn_parent() != 0) {
            fn_owner()->fn_80022E30()->fn_8002D3D4();
        }
    }

    // Sets up the animations
    static void fn_8022A66C(void* data);
    // Queues a move down the sheet
    void fn_8022A7F0(Struct_80026CAC h, Struct_80007C74 a, Struct_80007C74 b, Struct_80007C74 c);
    // Queues a jump
    void fn_8022AB9C(Struct_80026CAC h1, Struct_80026CAC h2, const Struct_80007C74& pos, float time);
    // Queues a fall towards target
    void fn_8022AF44(Struct_80021F3C* target, bool arg, bool flag);
    // Queues a climb
    void fn_8022B2C4(Struct_80026CAC h, Struct_80007C74 pos);
    // Whether it's running, or idle on the sheet
    bool fn_8022B64C();
    bool fn_8022B67C();
    // Empties the queue
    void fn_8022B6B4();
    // Whether it has its collision back
    bool fn_8022B70C();
    // Changes the state
    void fn_8022B754(int state, bool force);
    // Plays the animations
    void fn_8022BAAC(float dt);
    void fn_8022BCAC(float dt);
    void fn_8022BD64(float dt);
    // The arena (0 if none)
    Struct_80225C48* fn_8022C0EC();
    // Turns its collision and movement off and on
    void fn_8022C4FC(bool on);
    // Pushes it away from p until it's clear
    void fn_8022C5A8(float dt, Struct_80007C74* p);
    // Puts its collision back if there's nothing in the way
    bool fn_8022C7D4(Struct_80021F3C* o, Struct_80007C74* hit);
    // Lets go of its parent
    void fn_8022C898(bool restore);
    // Moves it beside target
    void fn_8022C968(Struct_80021F3C* target);
    // Steps the queue, walks to the arena, and keeps it on its place
    void fn_8022CD58(float dt);
    void fn_8022DB38(float dt);
    void fn_8022DE44();
    // Tells the object it was rescued
    void fn_8022E044();
    // Follows obj's animation
    void fn_8022E0E0(Struct_80021F3C* obj);
    // Its gravity, and the velocity that takes it to target in t
    Struct_80007C74 fn_8022E4A0();
    Struct_80007C74 fn_8022E4F8(Struct_80007C74 target, float t);
    // Starts a step
    void fn_8022EB98(Struct_8022A220_Node* n, Struct_80021F3C* obj);
    // Empties the queue and stops
    void fn_8022F828();

    /* 0x28 */ int unk28;               // the state
    /* 0x2C */ float unk2C;             // the time it has been in it
    /* 0x30 */ Struct_802350B4_Home unk30;  // where it walks to, and where it climbs
    /* 0x44 */ float unk44;             // how fast it runs
    /* 0x48 */ Struct_8022A220_Moves unk48;
    /* 0x8C */ Struct_802350B4_Home unk8C;  // where it spawned
    /* 0xA0 */ Struct_80007C74 unkA0;   // where it is on the sheet
    /* 0xAC */ Struct_80007C74 unkAC;   // the push it was given
    /* 0xB8 */ bool unkB8;
    /* 0xB9 */ bool unkB9;              // its collision is in the world
    /* 0xBA */ bool unkBA;              // it's being pushed clear
    /* 0xBC */ int unkBC;               // the collision masks it had
    /* 0xC0 */ int unkC0;
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ Struct_80026CAC unkCC;
    /* 0xD0 */ Struct_80104D88_Matrix unkD0;  // its frame while idle
    /* 0x110 */ bool unk110;
    /* 0x111 */ bool unk111;
    /* 0x114 */ Struct_8022A220_Unk114 unk114;
    /* 0x144 */ Struct_8022A220_Unk144 unk144;
    /* 0x16C */ bool unk16C;            // it's jumping off
    /* 0x16D */ bool unk16D;            // it's landing
    /* 0x16E */ bool unk16E;            // the animation has started
    /* 0x170 */ Struct_80026CAC unk170;  // the arena
    /* 0x174 */ Struct_8001C9D4 unk174[11];  // the animations
    /* 0x384 */ Struct_8001CAB8 unk384;      // the controller
    /* 0x45C */ Struct_8022A220_Params unk45C;
};

// Makes one for o from its data
Struct_8022A220* fn_8022A58C(Struct_80021F3C* o, Struct_8022A58C_Data* data);
// Its script functions (there are none) and its animation events (ignored)
void fn_8022F8C4(gmMachine* a_machine);
void fn_8022F8C8(void* data, Struct_8001C9D4* s, const char* event);

#endif
