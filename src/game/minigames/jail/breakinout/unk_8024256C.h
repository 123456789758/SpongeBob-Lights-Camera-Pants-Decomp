#ifndef GAME_UNK_8024256C_H
#define GAME_UNK_8024256C_H

#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/minigames/jail/breakinout/unk_802350B4.h"

// Breakin' Out: The mode part of a springpad (unk_8024256C.cpp). Placeholder names throughout.

class Struct_8023009C;
struct Struct_80022270;
class Struct_80225C48;

// A springpad: it moves between the spots the manager keeps, and the players let their inmates go
// at it
class Struct_8024256C : public Struct_8002CE84 {
public:
    Struct_8024256C();
    virtual ~Struct_8024256C();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    // NON-MATCHING: first draft
    Struct_80021F3C* fn_object() const { return Struct_80023F8C::unk4; }

    // Whether an animation is the one that's picked
    // NON-MATCHING: first draft
    bool fn_isPicked(int which) const { return unk28C && unk288 == which; }

    // Changes its state (again, if force)
    void fn_80242878(int state, bool force);
    void fn_802429B4(float dt);
    void fn_80243128(float dt);
    void fn_802431CC(float dt);
    void fn_80243530(float dt);
    // Turns to face the spot
    void fn_80243858(const Struct_80007C74* spot);
    // The manager
    Struct_80225C48* fn_80243884();
    void fn_80243ADC(Struct_8023009C* light);
    // Whether it can be given inmates
    bool fn_80243AE0();
    void fn_80243B10(float time);
    // Whether v is within reach of it
    bool fn_80243BF0(const Struct_80007C74* v);
    // Plays its bounce animation
    void fn_80243C34();
    // Stops it being pushed
    void fn_80243C48();

    /* 0x028 */ int unk28;               // its state
    /* 0x02C */ float unk2C;             // how long it's been in it
    /* 0x030 */ float unk30;             // until it can be given more
    /* 0x034 */ int unk34;               // which way round it goes
    /* 0x038 */ Struct_80007C74* unk38;  // the spot it's going to when spooked
    /* 0x03C */ Struct_80007C74* unk3C;  // the spot it's wandering to
    /* 0x040 */ Struct_80007C74* unk40;  // the spot it goes to next
    /* 0x044 */ float unk44;             // the nearest it has got to the spot
    /* 0x048 */ float unk48;             // how long since it got nearer
    /* 0x04C */ bool unk4C;              // it's circling
    /* 0x050 */ Struct_80236024_State unk50;
    /* 0x084 */ Struct_802361C0_State unk84;
    /* 0x0A8 */ Struct_8001C9D4 unkA8[5];  // idle, sideways, forward, backward, bounce
    /* 0x198 */ float unk198;              // its reach
    /* 0x19C */ float unk19C;              // how long it stays
    /* 0x1A0 */ float unk1A0;              // the time between two inmates
    /* 0x1A4 */ const char* unk1A4;        // the manager's name
    /* 0x1A8 */ Struct_80026CAC unk1A8;    // the manager
    /* 0x1AC */ Struct_8001CAB8 unk1AC;
    /* 0x284 */ bool unk284;               // it's far from the spot along x
    /* 0x285 */ bool unk285;               // the bounce is playing
    /* 0x286 */ bool unk286;
    /* 0x288 */ int unk288;                // the run animation
    /* 0x28C */ bool unk28C;               // one is picked
    /* 0x290 */ float unk290;              // how long it has been picked
    /* 0x294 */ float unk294;              // until it moves on
};

// Makes the part of the springpad o from its data
Struct_8024256C* fn_802427E0(Struct_80021F3C* o, Struct_80022270* data);
// Names its animations
void fn_80243B34(void* data);

#endif
