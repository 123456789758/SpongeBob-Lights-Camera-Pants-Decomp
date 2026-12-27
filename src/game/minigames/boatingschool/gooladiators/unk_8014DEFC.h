#ifndef GAME_UNK_8014DEFC_H
#define GAME_UNK_8014DEFC_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/sound/unk_80047788.h"
#include "engine/util/unk_8009A140.h"

// Goo-ladiators: The hook that picks the rider up and puts it back: the part of the type 0x4A
// objects (unk_8014DEFC.cpp). Placeholder names throughout.

class gmMachine;
class Struct_801506B8;
class Struct_8014DBDC;
class Struct_80042090;
struct Struct_8015053C_Data;

class Struct_800DC534;

class Struct_8003D0B4;

// The hook (the part of the type 0x4A object): it takes the rider (or any object) from where it's
// been left, brings it up to the hook, carries it back to where it started and sets it down. Its
// state is 1 (done), 2 (waiting), 3 (going to it), 4 (hooking it), 5 (going back up), 6 (carrying it
// back) or 7 (going away)
class Struct_8014DEFC : public Struct_8002CE84 {
public:
    Struct_8014DEFC();
    virtual ~Struct_8014DEFC();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on: finds what it hangs from
    virtual bool fn_vt14();
    // Lets go of its sound
    virtual void fn_vt34();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // Where its target is held (less where it's held from, if relative), where the rider it hangs
    // from is, and its target (if it's a rider, and whatever it is)
    Struct_80007C74 fn_8014E4B8(bool relative) const;
    Struct_80007C74 fn_8014E7C8() const;
    Struct_8014DBDC* fn_8014E844() const;
    Struct_80021F3C* fn_8014E8E0() const;
    Struct_801506B8* fn_8014E92C();
    Struct_801506B8* fn_riderPart();
    // Whether its target is a rider
    bool fn_hasRider() const { return fn_8014E844() != 0; }
    // Sets its target (and starts hooking)
    void fn_8014E9DC(const Struct_80026CAC* h);
    // Starts the state, and moves it on
    void fn_8014EA28(int state);
    // Moves its target by delta
    void fn_8014EB98(const Struct_80007C74* delta);
    // The states
    void fn_8014EE30(float dt);
    void fn_8014F178();
    void fn_8014F38C();
    void fn_8014F648();
    void fn_8014FAC8();
    void fn_8014FBC4();
    void fn_8014FD08();
    void fn_8014FDEC();
    void fn_8014FF34();
    void fn_80150018();
    void fn_801500E4();
    // Where the hook goes to pick up its target
    Struct_80007C74 fn_8014F014() const;
    // Finishes it (lets go of the target) when it's done
    void fn_80150104();
    // Puts it and its target on the world's list of objects to free
    void fn_801502D0();
    // Stops its sound
    void fn_stopSound();
    // The object it's a part of
    Struct_80021F3C* fn_owner() const { return Struct_80023F8C::unk4; }

    // The object it hangs from, and the one it's after
    /* 0x28 */ Struct_80026CAC unk28;
    /* 0x2C */ Struct_80026CAC unk2C;
    // The name of the bone
    /* 0x30 */ Struct_8009A2A8 unk30;
    /* 0x34 */ bool unk34;
    // Its state, and whether it's just changed
    /* 0x38 */ int unk38;
    /* 0x3C */ bool unk3C;
    // How far its target's held from where its hook is
    /* 0x40 */ Struct_80007C74 unk40;
    // How long it waits before it goes to its target, its speeds in each state, how far it goes up
    /* 0x4C */ float unk4C;
    /* 0x50 */ float unk50;
    /* 0x54 */ float unk54;
    /* 0x58 */ float unk58;
    /* 0x5C */ float unk5C;
    /* 0x60 */ float unk60;
    /* 0x64 */ float unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
    // How low it can go before it's done
    /* 0x70 */ float unk70;
    // How long it's waited
    /* 0x74 */ float unk74;
    // The sounds for going up and going down
    /* 0x78 */ const char* unk78;
    /* 0x7C */ const char* unk7C;
    // The sound playing
    /* 0x80 */ Struct_800477D4* unk80;
};

// Does nothing (it's handed the script machine, and has nothing to register)
void fn_80150510(gmMachine* a_machine);

// Draws the hook's beam (the render part's callback)
void fn_8014E638(Struct_80042090* part);
// Makes the hook for o from its data
Struct_8014DEFC* fn_8014E144(Struct_80021F3C* o, Struct_8015053C_Data* data);

#endif
