#ifndef GAME_UNK_80276FC0_H
#define GAME_UNK_80276FC0_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/util/unk_8009C08C.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802765C8.h"

// Hook, Line & Cheddar: The fishing line's mode part (unk_80276FC0.cpp), a state machine that
// carries a player up and down on the line, with the scripts' functions for a line. The names are
// made up.

class Struct_802769A0;

// The part of the object h is a handle to (0 if it's gone)
template <class T>
inline T* fn_partOf(const Struct_80026CAC& h) {
    Struct_80021F3C* o = fn_findObject(h);
    if (o != 0) {
        return static_cast<T*>(o->unk34);
    }
    return 0;
}

class gmMachine;
class gmThread;
class Struct_800477D4;
class Struct_8027FFDC;
class Struct_802840BC;

// The line's mode part: a state machine that carries a player up and down on the line
class Struct_80276FC0 : public Struct_8002CE84, public Struct_80125D00 {
public:
    Struct_80276FC0();
    virtual ~Struct_80276FC0();
    // Releases it
    virtual void fn_vt0C();
    virtual bool fn_vt14();
    virtual void fn_vt18();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);

    // The line object it's a part of
    Struct_802765C8* fn_object() { return static_cast<Struct_802765C8*>(Struct_80023F8C::unk4); }
    // Its state machine
    Struct_80125D00& fn_machine() { return *this; }
    // Switches to the state with the given name at once
    void fn_changeState(const Struct_8009A2A8& name) {
        fn_machine().fn_vt0C(name, true, 0.0f);
    }

    // Draws the line's lightning (the render part's callback)
    static void fn_802786B8(Struct_80042090* r);

    // Calls a function of the object's script with up to two objects, or an object and a number
    void fn_80278B5C(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b);
    void fn_80278E40(const Struct_8009A2A8& name, Struct_80021F3C* a, int n);
    // The manager object, and its part
    Struct_802769A0* fn_80279100();
    Struct_8027FFDC* fn_80279138();
    // The player on it (or the one before), and its part
    Struct_80021F3C* fn_80279184(bool current);
    Struct_802840BC* fn_802791D0(bool current);
    // Whether it's been off the screen long enough to be freed
    bool fn_80279230();
    // Whether it has a player
    bool fn_8027929C();
    // Whether a player can get on it
    bool fn_802792B0();
    // A player gets on it, and off it
    void fn_80279480(Struct_80021F3C* player, bool attached, bool respawn);
    void fn_80279648(bool fade);
    float fn_80279740();
    // Keeps the players it's caught
    void fn_80279748(Struct_80021F3C* o);
    void fn_80279808(Struct_80021F3C* o);
    int fn_802798C4();
    bool fn_802798CC();
    // Whether it's loading or loaded, and whether a player can load it
    bool fn_802798E0();
    bool fn_80279A7C();
    // Starts loading it
    void fn_80279C8C();
    // Releases the player loaded on it, t being how long it was charged
    void fn_80279D4C(float t);
    // How far it is from the height it's loaded at
    float fn_80279F14();
    // Moves it across the screen
    void fn_80279FFC(const Struct_80007C74& v);
    // Its top and bottom ends
    Struct_80007C74 fn_8027A0E0();
    Struct_80007C74 fn_8027A12C();
    float fn_8027A19C(bool b);
    bool fn_8027A1B4();
    // Whether it's coming back to a safe place
    bool fn_8027A1DC();
    // Sends it to a safe place for t seconds
    void fn_8027A320(float t, const Struct_80007C74& p);
    // The players warned that it's near
    bool fn_8027A468(const Struct_80026CAC& h);
    void fn_8027A4C8(const Struct_80026CAC& h);
    // Where the line comes down from
    Struct_80007C74 fn_8027A58C();
    // Steers it by the player's input (the new position)
    Struct_80007C74 fn_8027A6AC(float dt, bool noY);
    // Keeps its sounds going
    void fn_8027B148();

    // Its states: what each does when it's entered, and every step
    void fn_8027B304();
    void fn_8027B61C(float dt);
    void fn_8027BB28();
    void fn_8027BB2C(float dt);
    void fn_8027BDC0();
    void fn_8027BE18(float dt);
    void fn_8027C1BC();
    void fn_8027C1C8(float dt);
    void fn_8027C504();
    void fn_8027C55C(float dt);
    void fn_8027C948();
    void fn_8027C94C(float dt);
    void fn_8027CBE0();
    void fn_8027CC00(float dt);
    void fn_8027D084();
    void fn_8027D0A4(float dt);
    void fn_8027D73C();
    void fn_8027D740(float dt);
    void fn_8027DFC0();
    void fn_8027DFE8(float dt);
    void fn_8027E18C();
    void fn_8027E198(float dt);
    void fn_8027E2B0();
    void fn_8027E2B4(float dt);
    void fn_8027E964();
    void fn_8027E98C(float dt);
    void fn_8027EB68();
    void fn_8027EB6C(float dt);
    void fn_8027F204();
    void fn_8027F208(float dt);
    void fn_8027F20C();
    void fn_8027F210(float dt);
    void fn_8027F414();
    void fn_8027F420(float dt);
    void fn_8027F538();
    void fn_8027F53C(float dt);

    // The manager object
    /* 0x44 */ Struct_80026CAC unk44;
    // How many steps it's been off the screen
    /* 0x48 */ int unk48;
    // Its depth
    /* 0x4C */ float unk4C;
    /* 0x50 */ float unk50;
    // Where the player hangs from it
    /* 0x54 */ Struct_80007C74 unk54;
    /* 0x60 */ Struct_80007C74 unk60;
    // The player on it, and the one before
    /* 0x6C */ Struct_80026CAC unk6C;
    /* 0x70 */ Struct_80026CAC unk70;
    /* 0x74 */ float unk74;
    // The players it's caught
    /* 0x78 */ Struct_80009A94<Struct_80026CAC> unk78;
    /* 0x88 */ float unk88;
    // Its speed, and the last step's
    /* 0x8C */ Struct_80007C74 unk8C;
    /* 0x98 */ Struct_80007C74 unk98;
    // The time it sways by
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ bool unkA8;
    /* 0xAC */ float unkAC;
    // The height it swings back up to
    /* 0xB0 */ float unkB0;
    /* 0xB4 */ Struct_80007C74 unkB4;
    /* 0xC0 */ bool unkC0;
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ unsigned char unkC8;
    // The fade, the time waited and how long to wait
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    // The reeling and charging sounds
    /* 0xD8 */ Struct_800477D4* unkD8;
    /* 0xDC */ Struct_800477D4* unkDC;
    // Whether it's paused
    /* 0xE0 */ bool unkE0;
    // The players warned that it's near
    /* 0xE4 */ Struct_80009A94<Struct_80026CAC> unkE4;
    /* 0xF4 */ bool unkF4;
};

// Makes a line's mode part
Struct_8002CE84* fn_80278568(Struct_80021F3C* o, Struct_80022270* data);

// The scripts' functions for a line
int fn_8027FC38(gmThread* a_thread);
int fn_8027FDD0(gmThread* a_thread);
int fn_8027FF10(gmThread* a_thread);
int fn_8027FFDC(gmThread* a_thread);
void fn_802800B4(gmMachine* a_machine);

#endif
