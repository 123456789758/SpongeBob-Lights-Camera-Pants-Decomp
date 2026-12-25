#ifndef GAME_UNK_801D8428_H
#define GAME_UNK_801D8428_H

#include "engine/physics/unk_80007BC8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D7978.h"

class Struct_801D7BC4;
class Struct_801DC5E8;
class Struct_801E00A8;

// The Bouncers: The part of a piece of the food that falls onto the trays (unk_801D8428.cpp).
// Placeholder names throughout.

// The part of a piece of falling food: a state machine that takes it from the spawner to the trays,
// and then to the floor or off to the customers
class Struct_801D8004 : public Struct_8002CE84, public Struct_80125D00 {
public:
    Struct_801D8004();
    virtual ~Struct_801D8004();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();

    Struct_80125D00& fn_machine() { return *this; }
    // The state it's in, the one it left and the one it's waiting to go to ("None" if there isn't)
    Struct_80125D00_State* fn_state() {
        // NON-MATCHING: first draft
        Struct_80125D00_State* s = unk10;
        if (s == 0) {
            s = unk8->fn_801258F4("None");
        }
        return s;
    }
    Struct_80125D00_State* fn_lastState() {
        // NON-MATCHING: first draft
        Struct_80125D00_State* s = unkC;
        if (s == 0) {
            s = unk8->fn_801258F4("None");
        }
        return s;
    }
    Struct_80125D00_State* fn_nextState() {
        // NON-MATCHING: first draft
        Struct_80125D00_State* s = unk14;
        if (s == 0) {
            s = unk8->fn_801258F4("None");
        }
        return s;
    }
    // The tray it's on the way to
    Struct_801D7978* fn_tray() const {
        // NON-MATCHING: first draft
        return static_cast<Struct_801D7978*>(Struct_80023F8C::unk4);
    }
    // The spawner's part (0 if the spawner's gone)
    Struct_801DC5E8* fn_part();
    // The path it was thrown along
    Struct_801E00A8* fn_path();
    // Its object's transform, position and half extents in the world
    Struct_80007BC8 fn_transform() const;
    Struct_80007C74 fn_position() const;
    Struct_80007C74 fn_extent() const;
    // Puts its object at pos
    void fn_moveTo(const Struct_80007C74& pos);
    // The tray's leg of the flight it's on: the first, the last or one between
    const Struct_801D7978_Bounce* fn_bounce();

    // The spawner object (0 if it's gone)
    Struct_801D7BC4* fn_801D9210();
    // Starts it falling from pos toward tray i
    void fn_801D9248(Struct_80007C74 pos, int i);
    // Sets the spawner it came from
    void fn_801D9390(Struct_80026CAC h);
    // How far along the way to where it's going it is (0 if it isn't going to a player)
    float fn_801D939C();
    // Starts a leg of the flight
    void fn_801D96C4(float duration, float height, const Struct_80007C74& from,
                     const Struct_80007C74& to, const Struct_80007C74& spin);
    // Steps the flight on by dt (slowing the spin down as it lands if easeOut): how far it is
    float fn_801D97A0(float dt, bool easeOut);
    // v with each angle between 0 and a full turn
    Struct_80007C74 fn_801D9D20(const Struct_80007C74& v);
    // Turns from one angle toward another the short way, by w
    float fn_801D9F30(float from, float to, float w);
    // The half turn nearest to the angle a
    float fn_801DA15C(float a);
    // The arc's height at t (1 in the middle, 0 at both ends)
    float fn_801DA2C8(float t);
    // Whether it's in the second half of its way and above where it can be caught
    bool fn_801DA2E4();
    // Whether it can still be caught
    bool fn_801DA400();
    // How long it takes to the first tray and to the later ones
    float fn_801DA5F0();
    float fn_801DA66C();
    // How long until it passes the tray's time
    float fn_801DA6E8();
    void fn_801DA7E8(bool freeze);
    // Works out how long each leg of the flight takes
    void fn_801DA7F0();
    // Finds where on the arc from a by d, with the given height, it is at height y (0 to 1)
    float fn_801DB0B4(float height, float y, const Struct_80007C74& a, const Struct_80007C74& d);
    // Where it lands on the tray on the given side (0 first, 1 last)
    Struct_80007C74 fn_801DB1D8(int side);
    // The height a player catches it at
    float fn_801DB308();

    // The states: entering them and every step
    void fn_801DB3E8();  // BounceToHittingZone
    void fn_801DB794(float dt);
    void fn_801DB814();  // HittingZone
    void fn_801DB820(float dt);
    void fn_801DBC60();  // FallToGroundFromTray
    void fn_801DBDA0(float dt);
    void fn_801DBEC0();  // FallToGroundPastTrayHeight
    void fn_801DC0E8(float dt);
    void fn_801DC1EC();  // FinalBounce
    void fn_801DC410(float dt);
    void fn_801DC514();  // FadeOut
    void fn_801DC530(float dt);

    /* 0x44 */ Struct_8001CAB8 unk44;
    /* 0x11C */ Struct_8001C9D4 unk11C[3];  // idle, falling and fallen
    /* 0x1AC */ Struct_80026CAC unk1AC;     // the spawner
    // The leg of the flight: from where, to where, and where it is now
    /* 0x1B0 */ Struct_80007C74 unk1B0;
    /* 0x1BC */ Struct_80007C74 unk1BC;
    /* 0x1C8 */ Struct_80007C74 unk1C8;
    /* 0x1D4 */ float unk1D4;  // how high above the line it is
    /* 0x1D8 */ float unk1D8;  // how long the leg takes
    /* 0x1DC */ float unk1DC;  // how long it's been
    /* 0x1E0 */ float unk1E0;  // how high the leg goes
    /* 0x1E4 */ Struct_80007C74 unk1E4;  // how many turns it makes
    /* 0x1F0 */ Struct_80007C74 unk1F0;  // its angles at the start of the leg
    /* 0x1FC */ Struct_80007C74 unk1FC;  // its angles now
    /* 0x208 */ int unk208;   // which bounce it's on (-1 before the first)
    /* 0x20C */ bool unk20C;  // whether it's gone past the tray
    /* 0x210 */ int unk210;   // the tray
    /* 0x214 */ bool unk214;  // whether the times have been worked out
    /* 0x218 */ float unk218;
    /* 0x21C */ float unk21C;
    /* 0x220 */ float unk220;
    /* 0x224 */ float unk224;
    /* 0x228 */ float unk228;
    /* 0x22C */ bool unk22C;  // whether it's frozen
    /* 0x22D */ bool unk22D;
};

// Makes a piece of food's part for o
Struct_8002CE84* fn_801D8E64(Struct_80021F3C* o, Struct_80022270* data);
// Sets up its animations (data is the part)
void fn_801D915C(void* data);

#endif
