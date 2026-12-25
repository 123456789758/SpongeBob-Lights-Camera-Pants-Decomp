#ifndef GAME_UNK_801DFF1C_H
#define GAME_UNK_801DFF1C_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/util/unk_8005CC4C.h"

class gmThread;
class Struct_801E00A8;
class Struct_801DC5E8;
class Struct_801DDCD0;

// The Bouncers: The tray path part (unk_801DFF1C.cpp): it keeps the path's points, its spawner and
// its two players, with the scripts' functions of the team manager. Placeholder names throughout.

// Makes a path part for o
Struct_801E00A8* fn_801DFFE4(Struct_80021F3C* o, Struct_80022270* data);

// The part of a path object: the spawner it feeds, the two players who work it and its points
class Struct_801E00A8 : public Struct_8002CE84 {
public:
    Struct_801E00A8() : Struct_8002CE84(0, 4, 0) {
        // NON-MATCHING: first draft
        unk34 = false;
        unk38 = 1.0f;
        unk28.unk0 = 0;
        unk2C.unk0 = 0;
        unk2C.unk0 = 0;
    }
    virtual ~Struct_801E00A8();
    virtual void fn_vt0C();
    virtual bool fn_vt14();
    virtual void fn_vt18();
    virtual void fn_vt2C(float dt);

    // Runs the path object's script function with the given name, with up to two objects
    void fn_801E021C(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b);
    // The spawner object, and its spawner part
    Struct_80021F3C* fn_801E0500() const;
    Struct_801DC5E8* fn_801E0538() const;
    // A player (0 or 1), and its part
    Struct_80021F3C* fn_801E0584(int i) const;
    Struct_801DDCD0* fn_801E05D0(int i) const;
    // Takes on a player
    void fn_801E0630(Struct_80021F3C* o);
    // Where the i'th point is
    Struct_80007C74 fn_801E066C(int i);
    // Which player has the given id (-1 if neither)
    int fn_801E06F0(int id) const;
    bool fn_801E07A0() const;
    // Fills the points from the object's group, in order of x
    void fn_801E0808();

    /* 0x28 */ Struct_80026CAC unk28;  // the spawner
    /* 0x2C */ Struct_80026CAC unk2C;  // the players
    /* 0x30 */ Struct_80026CAC unk30;
    /* 0x34 */ bool unk34;
    /* 0x38 */ float unk38;  // the game speed multiplier
    /* 0x3C */ Struct_8005CC4C<Struct_80026CAC> unk3C;  // the points
};

// Compares two points (by x, backwards if lbl_804E6A48 is set)
int fn_801DFF1C(const void* a, const void* b);
extern bool lbl_804E6A48;

// A script function: lets the spawner's script change the speed
int fn_801E0994(gmThread* a_thread);
// Registers the team manager's script functions
void fn_801E0FB8(gmMachine* a_machine);

#endif
