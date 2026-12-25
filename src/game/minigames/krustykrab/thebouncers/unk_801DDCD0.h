#ifndef GAME_UNK_801DDCD0_H
#define GAME_UNK_801DDCD0_H

// The Bouncers: The tray players (unk_801DDCD0.cpp): the behaviour part of the two players who
// carry trays along a path. Placeholder names throughout.

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "game/players/unk_800BE874.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D8218.h"

class gmThread;
class gmMachine;
class Struct_801E00A8;

// The part of a tray player: a state machine (Idle and Move) driven by the pad or the computer
class Struct_801DDCD0 : public Struct_800BE874, public Struct_80125D00 {
public:
    Struct_801DDCD0();
    virtual ~Struct_801DDCD0();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();
    // 0x801DFD60
    // Its animations
    virtual Struct_8001C9D4* fn_vt54(int* count)
    {
        *count = 3;
        return unk3B8;
    }
    // Names them
    virtual void fn_vt58();

    Struct_80125D00& fn_machine() { return *this; }
    Struct_801D8218* fn_player() const
    {
        // NON-MATCHING: first draft
        return static_cast<Struct_801D8218*>(Struct_80023F8C::unk4);
    }

    // The part of the path it's on (0 if it's gone)
    Struct_801E00A8* fn_801DEA98() const;
    // Goes to the i'th point
    void fn_801DEAE4(int i);
    // Puts the player at p
    void fn_801DEB88(const Struct_80007C74* p);
    Struct_80007C74 fn_801DEC6C();
    // Swaps sides
    void fn_801DECB8();
    // Starts the bounce and fall animations
    void fn_801DEE48();
    void fn_801DEE54();
    // Makes its tray and puts it on its bone
    void fn_801DEE60();
    // Keeps the tray on the bone
    void fn_801DEF70();
    // Reads the pad
    void fn_801DF024();
    // Runs the object's script function with the given name, with a number
    void fn_801DE588(const Struct_8009A2A8& name, int i);
    // The same, with an object and a number
    void fn_801DE7E0(const Struct_8009A2A8& name, Struct_80021F3C* o, int i);
    // The Idle state: entering it and every step, and the same for Move
    void fn_801DF318();
    void fn_801DF32C(float dt);
    void fn_801DF944();
    void fn_801DFB04(float dt);

    /* 0x3B8 */ Struct_8001C9D4 unk3B8[3];
    /* 0x448 */ int unk448;  // which animation plays
    /* 0x44C */ Struct_80026CAC unk44C;  // the path
    /* 0x450 */ Struct_80026CAC unk450;  // the tray
    /* 0x454 */ int unk454;  // which side it's on
    /* 0x458 */ int unk458;  // which way it's going
    /* 0x45C */ int unk45C;  // the point it was at
    /* 0x460 */ int unk460;  // the point it's at
    /* 0x464 */ int unk464;  // the point it's going to
    /* 0x468 */ bool unk468;  // whether the stick has been let go
    /* 0x46C */ Struct_80026CAC unk46C;  // the object it's watching
    /* 0x470 */ bool unk470;  // whether it's frozen
    /* 0x474 */ float unk474;
    /* 0x478 */ float unk478;
};

// Makes a tray player's part for o from its data
Struct_801DDCD0* fn_801DE214(Struct_80021F3C* o, Struct_80022270* data);
// Keeps a player's tray on it before it's drawn
void fn_801DE4D4(Struct_80042090* p);
// The script functions, and the part that registers them
int fn_801DFC80(gmThread* a_thread);
void fn_801DFD0C(gmMachine* a_machine);

#endif
