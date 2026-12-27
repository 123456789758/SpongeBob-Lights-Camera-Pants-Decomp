#ifndef GAME_UNK_802267DC_H
#define GAME_UNK_802267DC_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_8000C478.h"
#include "game/objects/unk_800DC2D4.h"

// Breakin' Out: The police claw's mode part (unk_802267DC.cpp). Placeholder names throughout.

struct Struct_80226988_Data;

// The claw: it flies to a player, catches them, takes them to the containment and drops them in
class Struct_802267DC : public Struct_8002CE84 {
public:
    Struct_802267DC();
    virtual ~Struct_802267DC();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // The claw's object
    Struct_80021F3C* fn_owner() { return Struct_80023F8C::unk4; }
    // Its mover
    Struct_800DC534* fn_mover() { return static_cast<Struct_800DC534*>(fn_owner()->unk28); }

    // Turns the two hands to angle (one each way), and one of them
    void fn_80226EE4(float angle);
    void fn_80226CC0(int i, float angle);
    // The player it's after, and their mode part
    Struct_80021F3C* fn_802270E8();
    class Struct_802384A8* fn_80227134();
    // Takes h as the player to go after (false if it can't just now)
    bool fn_802271BC(const Struct_80026CAC& h);
    // Pauses and unpauses
    void fn_8022734C(bool pause);
    // Whether it still has its player
    bool fn_hasPlayer();
    // Lets go of the player, and also goes back to idling
    void fn_802273DC();
    void fn_80227420();
    // Changes the state
    void fn_802274DC(int state);
    // Moves the player by delta
    void fn_8022767C(const Struct_80007C74& delta);
    // The states' steps and starts
    void fn_80227A60(float dt);
    Struct_80007C74 fn_80227BEC();
    void fn_80227DF0(float dt);
    void fn_80227FE4(float dt);
    void fn_80228054(float dt);
    bool fn_802284F8(float dt);
    bool fn_80228918(float dt, bool full);
    void fn_80228E00(const Struct_80007C74& delta);
    void fn_80228F80();
    void fn_802294E0();
    void fn_802295AC();
    void fn_80229824(float dt);
    void fn_802299EC();
    void fn_80229A24(float dt);
    void fn_80229E84();
    void fn_80229F58(float dt);
    void fn_80229FBC();
    // Frees the object
    void fn_8022A138();

    /* 0x28 */ Struct_80026CAC unk28;  // the player
    /* 0x2C */ int unk2C;              // the state
    /* 0x30 */ bool unk30;             // the state has just changed
    /* 0x31 */ bool unk31;             // it has dropped the player in
    /* 0x32 */ bool unk32;             // it has caught the player
    /* 0x34 */ float unk34;            // the nearest it has got
    /* 0x38 */ float unk38;            // the smallest angle it has had
    /* 0x3C */ Struct_80007C74 unk3C;  // where it was, relative to the player
    /* 0x48 */ float unk48;            // how far it has risen
    /* 0x4C */ float unk4C;            // the time it waits before starting
    /* 0x50 */ float unk50;            // its speeds
    /* 0x54 */ float unk54;
    /* 0x58 */ float unk58;
    /* 0x5C */ float unk5C;
    /* 0x60 */ float unk60;
    /* 0x64 */ float unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
    /* 0x70 */ Struct_80007C74 unk70;  // the velocity
    /* 0x7C */ float unk7C;            // the time in this state
    /* 0x80 */ bool unk80;             // don't catch the player
    /* 0x81 */ bool unk81;             // paused
    /* 0x84 */ int unk84;              // the movement flags kept while paused
    /* 0x88 */ Struct_80026CAC unk88;  // the object's seat
    /* 0x8C */ float unk8C;            // the hands' angle
    /* 0x90 */ Struct_80026CAC unk90[2];  // the hands
    /* 0x98 */ Struct_80009A94<Struct_8000DCDC> unk98;  // planes it's kept in front of
    /* 0xA8 */ Struct_80007C74 unkA8;  // the point over the player
    /* 0xB4 */ bool unkB4;             // unkA8 has been worked out
};

// Makes one for o from its data
Struct_802267DC* fn_80226988(Struct_80021F3C* o, Struct_80226988_Data* data);

#endif
