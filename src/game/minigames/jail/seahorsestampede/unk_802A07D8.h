#ifndef GAME_UNK_802A07D8_H
#define GAME_UNK_802A07D8_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "game/players/unk_800BE874.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/jail/seahorsestampede/unk_8029A7D0.h"

// Seahorse Stampede: The players (unk_802A07D8.cpp): a character that either a pad or the computer
// steers, which carries, passes and catches the ball. Placeholder names throughout.

class gmMachine;
class Struct_800331EC;

// What a player is made from (only what's read)
struct Struct_802A0A0C_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;  // the ball object's name
    /* 0xC8 */ int unkC8;          // the team
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;  // angles, in degrees
    /* 0xD8 */ float unkD8;
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ float unkF4;
    /* 0xF8 */ float unkF8;
};

// Sets a vector to 0, or to one of a matrix's rows
static inline void fn_clear(Struct_80007C74* v) {
    v->x = 0.0f;
    v->y = 0.0f;
    v->z = 0.0f;
}
static inline void fn_copy(Struct_80007C74* out, const RwV3d& v) {
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
}

// What a player is good at, and where it starts from
struct Struct_802A07D8_Skill {
    Struct_802A07D8_Skill() {
        unk0 = 0;
        unk4 = (Struct_80021F3C*)0;
        unk20 = -1.0f;
        unk34 = 0.5f;
        unk38 = -22.0f;
        unk40.fn_identity();
    }

    // Stops it from catching for a while
    void fn_letGo() { unk20 = unk1C; }

    /* 0x00 */ const char* unk0;  // the ball object's name
    /* 0x04 */ Struct_80026CAC unk4;
    /* 0x08 */ int unk8;     // its team
    /* 0x0C */ float unkC;   // its radius
    /* 0x10 */ float unk10;  // how far it reaches
    /* 0x14 */ float unk14;  // the cosine of the angle it catches within
    /* 0x18 */ float unk18;  // how fast it goes with the ball
    /* 0x1C */ float unk1C;  // how long it can't catch after letting go
    /* 0x20 */ float unk20;  // the time left
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;  // the cosine of the angle it tackles within
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;  // how long the jump takes
    /* 0x38 */ float unk38;  // the gravity of the jump
    /* 0x40 */ Struct_80104D88_Matrix unk40;  // where it starts from
};

// A player's jump into the goal
struct Struct_802A07D8_Jump {
    Struct_802A07D8_Jump() {
        unk0 = 0;
        unk4.x = 0.0f;
        unk4.y = 0.0f;
        unk4.z = 0.0f;
        unk10.x = 0.0f;
        unk10.y = 0.0f;
        unk10.z = 0.0f;
        unk1C = 0.0f;
        unk20 = 0.0f;
        unk24 = 0.0f;
    }

    /* 0x00 */ int unk0;              // its step
    /* 0x04 */ Struct_80007C74 unk4;  // its ends
    /* 0x10 */ Struct_80007C74 unk10;
    /* 0x1C */ float unk1C;  // its height
    /* 0x20 */ float unk20;  // and its vertical speed
    /* 0x24 */ float unk24;  // and time
};

// A player's mode part (object type 0x8A)
class Struct_802A07D8 : public Struct_800BE874 {
public:
    Struct_802A07D8();
    virtual ~Struct_802A07D8();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count);
    virtual void fn_vt58();

    // The object the ball handle is for (0 if it's gone)
    Struct_80021F3C* fn_ball() const { return fn_getObject(unk3A0.unk4); }

    // Has it just let go of the ball, so that it can't catch it at once
    void fn_letGo() { unk3A0.fn_letGo(); }

    // Heads for the ball if nobody has it
    bool fn_goForBall() {
        Struct_80021F3C* ball = fn_ball();
        if (ball != 0 && ball->fn_vt44() == 0x89u &&
            static_cast<Struct_8029A7D0*>(ball->unk34)->fn_8029EF48() < 1) {
            fn_copy(&unk430, ball->unk6C->unk10.unk30);
            unk424 = unk144;
            return true;
        }
        return false;
    }

    // Sets what it's doing (0 nothing, 1 the script moves it, 2 jumping to the goal)
    void fn_802A0C00(int state);
    // Steps it on by dt
    void fn_802A0D80(float dt);
    // Steers it from its pad (or the computer) and moves it
    void fn_802A0E10(float dt);
    // Passes the ball, if it has it
    bool fn_802A19BC();
    // Tackles the player with the ball
    bool fn_802A1A90();
    // Just animates
    void fn_802A1FF4(float dt);
    // Jumps to the goal with the ball and scores
    void fn_802A205C(float dt);
    // Keeps away from the other players
    void fn_802A2F48();
    // Steers it when nobody's pad does
    void fn_802A3748(float dt);
    // The computer's steering, from where the carrier is
    void fn_802A3978(Struct_80021F3C* carrier, Struct_802A07D8* carrierPart, float dt);
    void fn_802A4820(Struct_80021F3C* carrier, Struct_802A07D8* carrierPart, float dt);
    // Lets go of the ball
    void fn_802A4840();
    // Picks the movement animation from how fast it's going
    void fn_802A48DC(Struct_800331EC* mover, Struct_8001DA18* e);
    // Moves it and picks up, carries and catches the ball
    void fn_802A4BC8(float dt);

    /* 0x39C */ int unk39C;  // what it's doing
    /* 0x3A0 */ Struct_802A07D8_Skill unk3A0;
    /* 0x420 */ float unk420;  // its speed
    /* 0x424 */ float unk424;  // the speed it's to go at
    /* 0x428 */ float unk428;  // how long it still tries to take the ball
    /* 0x42C */ float unk42C;  // which side it was thrown to
    /* 0x430 */ Struct_80007C74 unk430;  // where it's going
    /* 0x43C */ Struct_80007C74 unk43C;  // and where it was going
    /* 0x448 */ Struct_802A07D8_Jump unk448;
    /* 0x470 */ Struct_8001C9D4 unk470[9];
    /* 0x620 */ float unk620;
    /* 0x624 */ float unk624;
    /* 0x628 */ float unk628;
    /* 0x62C */ float unk62C;  // which way it drifts (1 or -1)
    /* 0x630 */ float unk630;  // the drift's angle
    /* 0x634 */ float unk634;  // the computer's timers
    /* 0x638 */ float unk638;
    /* 0x63C */ float unk63C;
};

// Makes a new player for o from data
Struct_802A07D8* fn_802A0A0C(Struct_80021F3C* o, Struct_802A0A0C_Data* data);
// Turns a matrix about its up axis, and transforms a point by a matrix
void fn_802A69F4(RwMatrix* m, float angle);
void fn_802A6AC4(const RwMatrix* m, Struct_80007C74* p);
// Makes the players' scripts' functions known to the machine
void fn_802A697C(gmMachine* m);

#endif
