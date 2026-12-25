#ifndef GAME_UNK_801090C0_H
#define GAME_UNK_801090C0_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/memory/unk_8009597C.h"
#include "game/players/unk_800BE874.h"

// Flippin' Out: The counter's characters (unk_801090C0.cpp): the part that makes an object a
// character behind the counter (the catcher and flipper of the bench game), played by a pad or by
// itself, the script functions of the bench, and the setup of them. Placeholder names throughout.

class gmMachine;
class Struct_80104D88;
class Struct_80031DC8;
class Struct_8001DA18;
struct Struct_80104D88_Matrix;

// A place in the line of moves the character has been told to make
struct Struct_801090C0_Node {
    // Where to (-1 for anywhere), and the node before and after
    /* 0x00 */ int unk0;
    /* 0x04 */ Struct_801090C0_Node* unk4;
    /* 0x08 */ Struct_801090C0_Node* unk8;
};

// The line of moves the character has been told to make
struct Struct_801090C0_Queue {
    Struct_801090C0_Queue() {
        unk4 = 0;
        unk0 = 0;
    }
    ~Struct_801090C0_Queue() { fn_clear(); }
    // Frees the line
    void fn_clear() {
        Struct_801090C0_Node* n = unk0;
        while (n != 0) {
            Struct_801090C0_Node* next = n->unk8;
            fn_80095A24(n);
            n = next;
        }
        unk4 = 0;
        unk0 = 0;
    }
    // Puts a move at the end
    void fn_push(int to) {
        Struct_801090C0_Node* n = static_cast<Struct_801090C0_Node*>(fn_800959F4(sizeof(Struct_801090C0_Node), 0));
        n->unk0 = to;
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
    // Takes the move at the start off
    void fn_pop() {
        if (unk4 != 0) {
            Struct_801090C0_Node* first = unk0;
            if (unk4 == first) {
                fn_80095A24(unk4);
                unk0 = 0;
                unk4 = 0;
            } else {
                unk0 = first->unk8;
                unk0->unk4 = 0;
                fn_80095A24(first);
            }
        }
    }
    // Where the move at the start goes to (-1 if there isn't one)
    int fn_first() const {
        int to = -1;
        if (unk0 != 0) {
            to = unk0->unk0;
        }
        return to;
    }

    /* 0x00 */ Struct_801090C0_Node* unk0;
    /* 0x04 */ Struct_801090C0_Node* unk4;
};

// How the character plays by itself: how often it decides what to do, how long since it did and
// since it last moved, how long it waits between moves, how badly it plays, and its line of moves
struct Struct_801090C0_Auto {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ Struct_801090C0_Queue unk14;
};

// What the character is made from: its data's own part, after what every object's has
struct Struct_801090C0_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x64];
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ const char* unkD8;
    /* 0xDC */ int unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ const char* unkEC;
    /* 0xF0 */ const char* unkF0;
    /* 0xF4 */ float unkF4;
    /* 0xF8 */ float unkF8;
};

// The character's behaviour part (made by fn_80109184): it steps along the counter's three
// places, catching and flipping the food the bench throws, scores for it, and tells its script
class Struct_801090C0 : public Struct_800BE874 {
public:
    Struct_801090C0() {
        unk418 = false;
        unk419 = false;
        unk41A = false;
        unk3F0 = 1;
        unk41C = 0;
        unk424 = false;
        unk3A0.unk4 = 0.0f;
        unk3A0.unk8 = 0.0f;
        unk39C = 3;
        unk428 = 0;
        unk42C = 0;
        unk430 = false;
        unk434 = 0;
    }
    virtual ~Struct_801090C0();
    virtual void fn_vt0C();
    virtual bool fn_vt14();
    virtual void fn_vt2C(float dt);
    virtual Struct_8001C9D4* fn_vt54(int* count);
    virtual void fn_vt58();

    // The object it's a part of
    Struct_80021F3C* fn_object() const { return Struct_80023F8C::unk4; }
    // Starts the next state, and steps the one it's in
    void fn_80109A0C(int state, bool force);
    void fn_findPlace(Struct_80104D88* bench, int lane, const Struct_80007C74& offset, Struct_80104D88_Matrix& m);
    void fn_8010949C();
    void fn_8010A4F4(float dt);
    void fn_8010A764(float dt);
    void fn_8010AA1C();
    void fn_8010AA48(float dt);
    // Moves a place along the counter
    void fn_8010AADC(bool left);
    // Flips what's on the place it's at
    void fn_8010ADD4(bool catching);
    // Blends its animations
    void fn_8010B56C(Struct_80031DC8* move, Struct_8001DA18* anim);
    // Where the food is for a place (the character's own if there is no such place)
    Struct_80007C74 fn_place(int lane) {
        Struct_80007C74 p = fn_object()->unk6C->unk10.unk30;
        p.y += unk3E0;
        p.z += unk3DC;
        if (lane >= 0 && lane < 3) {
            p.x = unk3F4[lane].x;
            p.z = unk3F4[lane].z + unk3DC;
        }
        return p;
    }
    Struct_80007C74 fn_80109B84(int lane);
    // Whether the food (of a kind) at p is caught (1), within reach of a place (2) or has fallen (3);
    // 0 if it's still in the air
    int fn_80109BDC(Struct_80007C74* p, int type);
    // Adds to the score, and tells the script
    void fn_8010A16C(int delta);
    // Puts a move on the line (it may be thrown off at random)
    void fn_8010A428(int to, bool wild);
    // Scores for a catch, and tells the script
    void fn_8010B254(int points, int type);

    // The state it's in (0 waiting, 1 scripted, 2 moving, 3 starting)
    /* 0x39C */ int unk39C;
    // How it plays by itself
    /* 0x3A0 */ Struct_801090C0_Auto unk3A0;
    /* 0x3BC */ int unk3BC;
    // Where the places are from its own, and how far its hands reach
    /* 0x3C0 */ float unk3C0;
    /* 0x3C4 */ float unk3C4;
    /* 0x3C8 */ float unk3C8;
    /* 0x3CC */ float unk3CC;
    /* 0x3D0 */ float unk3D0;
    // The bench it works at, and which side of it
    /* 0x3D4 */ const char* unk3D4;
    /* 0x3D8 */ int unk3D8;
    /* 0x3DC */ float unk3DC;
    /* 0x3E0 */ float unk3E0;
    /* 0x3E4 */ float unk3E4;
    // The bone and the model of what it holds
    /* 0x3E8 */ const char* unk3E8;
    /* 0x3EC */ const char* unk3EC;
    // The place it's at
    /* 0x3F0 */ int unk3F0;
    /* 0x3F4 */ Struct_80007C74 unk3F4[3];
    /* 0x418 */ bool unk418;
    /* 0x419 */ bool unk419;
    /* 0x41A */ bool unk41A;
    /* 0x41C */ int unk41C;
    // The bench's handle
    /* 0x420 */ Struct_80026CAC unk420;
    /* 0x424 */ bool unk424;
    /* 0x428 */ int unk428;
    /* 0x42C */ int unk42C;
    /* 0x430 */ bool unk430;
    /* 0x434 */ int unk434;
    // Its animations: cooking, catching, and flipping left and right
    /* 0x438 */ Struct_8001C9D4 unk438[4];
};

// Makes the part for o from its data
Struct_8002CE84* fn_80109184(Struct_80021F3C* o, Struct_80022270* data);

// Registers the bench's script functions for objects of the game's type
void fn_80108F98(gmMachine* a_machine);

#endif
