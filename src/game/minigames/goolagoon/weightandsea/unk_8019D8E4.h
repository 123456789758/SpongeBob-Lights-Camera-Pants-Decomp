#ifndef GAME_UNK_8019D8E4_H
#define GAME_UNK_8019D8E4_H

#include "game/players/unk_800BE874.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/unk_80021BB0.h"
#include <stdlib.h>

class gmMachine;
class gmThread;

// Weight & Sea: The lifting machine part (unk_8019D8E4.cpp): the lifter, who takes weights on the
// bar at either end and lifts them. Placeholder names throughout.

// What the lifter's made from: the data of the part it's based on, then the names it needs
struct Struct_8019D448_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;  // the weight station's object
    /* 0xC8 */ const char* unkC8;  // the bones at the two ends of the bar
    /* 0xCC */ const char* unkCC;
    /* 0xD0 */ const char* unkD0;  // the bone the bar's at
    /* 0xD4 */ float unkD4;        // how far along the bar the first weight goes
};

// A load out: the letters of the weights to put on each end
struct Struct_8019D448_LoadOut {
    // 0x801A238C
    Struct_8019D448_LoadOut() {
        unk0[0] = 0;
        unk5[0] = 0;
        unkC = 1.0f;
        unk10 = false;
    }

    /* 0x00 */ char unk0[5];
    /* 0x05 */ char unk5[5];
    /* 0x0C */ float unkC;  // how easy it is
    /* 0x10 */ bool unk10;  // whether it's still to be lifted
};

// The lifter. Its state (unk39C) is 0 idle, 1 waiting, 2 readying, 3 lifting and 4 failing.
class Struct_8019D448 : public Struct_800BE874 {
public:
    Struct_8019D448() : unk3A0(0), unk3A4(0), unk3A8(0), unk3AC(0), unk3B0(0) {
        unk39C = 0;
        unk3CC[1] = 0;
        unk3CC[0] = 0;
        unk3D4[0] = 0;
        unk3D9[0] = 0;
        unk3E0 = rand() % 10;
        unk3E4 = 0;
        unk3E8 = true;
    }
    virtual ~Struct_8019D448();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual Struct_8001C9D4* fn_vt54(int* count);
    virtual void fn_vt58();
    virtual void fn_vt5C(Struct_8001C9D4* s, const char* event);

    // Sets it up from its data
    void fn_8019DAE0(Struct_8019D448_Data* data);
    // Takes the last weight off if the load can't be finished
    void fn_8019DD88();
    // The states
    void fn_8019DD40(float dt);
    void fn_8019E760(float dt);
    void fn_8019E7A8(float dt);
    void fn_8019E934(float dt);
    void fn_8019F2D0(float dt);
    // Whether it's ready to lift
    bool fn_8019E90C();
    // Lifts, well or badly depending on how far off centre (x, y) is
    void fn_8019ED00(float x, float y, float rangeX, float rangeY);
    // Which end of the bar o is at
    int fn_8019F854(Struct_80021F3C* o);
    int fn_8019FAFC(Struct_80021F3C* o);
    // Where an end of the bar is, and the bar
    void fn_8019FDA4(int end, Struct_80007C74* pos, Struct_80007C74* bar);
    // Keeps o away from the bar's ends
    void fn_8019FE48(Struct_80021F3C* o, Struct_80021F3C* from, int end);
    // Puts the weight on an end of the bar
    void fn_801A03D8(int end, Struct_80021F3C* weight);
    // Whether a load out can still be made with the weight (or the letter) on the end
    bool fn_801A050C(int end, Struct_80021F3C* weight);
    bool fn_801A0834(int end, char letter);
    // The load out that's on the bar (-1 if none), and how easy it is
    int fn_801A0AE4();
    float fn_801A0C10();
    // The weight o should fetch next
    Struct_80021F3C* fn_801A0C58(Struct_80021F3C* o, Struct_80021F3C* holder);
    Struct_80021F3C* fn_801A1034(Struct_80021F3C* o, int end);
    int fn_801A12D8(Struct_80021F3C* weight, int end);
    // Which load outs can still be made
    void fn_check(int i, bool& b, int trim0, int trim1) const;
    void fn_checkAny(bool& any, int trim0, int trim1) const;
    void fn_checkAll(bool& any, bool* fits) const;
    // Where the two ends of the bar and the bar are
    void fn_801A1314(Struct_80007C74* end0, Struct_80007C74* end1, Struct_80007C74* bar);
    // Call functions in the object's script
    void fn_801A1738(const char* event);
    void fn_801A1968(const char* event, const char* a, const char* b);

    /* 0x39C */ int unk39C;  // what it's doing
    /* 0x3A0 */ int unk3A0;  // the step of readying, lifting and failing
    /* 0x3A4 */ int unk3A4;
    /* 0x3A8 */ Struct_8001C9D4* unk3A8;  // the lift's animation
    /* 0x3AC */ int unk3AC;
    /* 0x3B0 */ Struct_8001C9D4* unk3B0;  // the failed lift's animation
    /* 0x3B4 */ const char* unk3B4;       // the bones at the two ends of the bar
    /* 0x3B8 */ const char* unk3B8;
    /* 0x3BC */ const char* unk3BC;  // the bone the bar's at
    /* 0x3C0 */ const char* unk3C0;  // the weight station's object's name
    /* 0x3C4 */ Struct_80026CAC unk3C4;
    /* 0x3C8 */ float unk3C8;
    /* 0x3CC */ int unk3CC[2];  // how many weights on each end
    /* 0x3D4 */ char unk3D4[5];  // their letters
    /* 0x3D9 */ char unk3D9[5];
    /* 0x3E0 */ int unk3E0;   // the load out to hint at first
    /* 0x3E4 */ int unk3E4;   // the end last loaded
    /* 0x3E8 */ bool unk3E8;  // whether the game goes on
    /* 0x3EC */ Struct_8019D448_LoadOut unk3EC[10];
    /* 0x4B4 */ Struct_8001C9D4 unk4B4[14];
};

// Makes the lifter's part from its data
Struct_8019D448* fn_8019D968(Struct_80021F3C* o, Struct_8019D448_Data* data);
// The lifter's script functions
int fn_801A1C24(gmThread* a_thread);
int fn_801A1E14(gmThread* a_thread);
int fn_801A1F80(gmThread* a_thread);
int fn_801A2278(gmThread* a_thread);
void fn_801A235C(gmMachine* a_machine);

#endif
