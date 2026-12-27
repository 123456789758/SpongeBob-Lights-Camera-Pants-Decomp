#ifndef GAME_UNK_802840BC_H
#define GAME_UNK_802840BC_H

// Hook, Line & Cheddar: The fishing-line players (unk_802840BC.cpp): the behaviour part of the
// players, who ride the lines. Placeholder names throughout.

#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/util/unk_8009A140.h"
#include "game/players/unk_800BE874.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_8028010C.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_80276CE4.h"

class Struct_802765C8;
class gmThread;
class Struct_802B426C;
class gmMachine;

// The collidable of a player (only the fields used)
struct Struct_802840BC_Shape {
    /* 0x00 */ char unk0[0x3C];
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;
};

// The part of a fishing-line player: a state machine driven by the pad or the computer
class Struct_802840BC : public Struct_800BE874, public Struct_80125D00 {
public:
    Struct_802840BC();
    virtual ~Struct_802840BC();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();
    // 0x8028AE78
    // Its animations
    virtual Struct_8001C9D4* fn_vt54(int* count)
    {
        *count = 8;
        return unk3B8;
    }
    virtual void fn_vt58();

    Struct_80125D00& fn_machine() { return *this; }
    // The state it's in, and the one it's waiting to go to ("None" if there isn't)
    Struct_80125D00_State* fn_state() {
        Struct_80125D00_State* s = unk10;
        if (s == 0) {
            s = unk8->fn_801258F4("None");
        }
        return s;
    }
    Struct_80125D00_State* fn_nextState() {
        Struct_80125D00_State* s = unk14;
        if (s == 0) {
            s = unk8->fn_801258F4("None");
        }
        return s;
    }
    Struct_80276CE4* fn_player() const
    {
        return static_cast<Struct_80276CE4*>(Struct_80023F8C::unk4);
    }
    // How far through the i'th animation is
    float fn_animPhase(int i)
    {
        Struct_8001E37C* a = unk3B8[i].unk4;
        return a != 0 ? a->fn_phase() : 0.0f;
    }

    // Shows the i'th animation alone for this step
    void fn_play(int i)
    {
        unk68.fn_8001CE00(fn_player()->unk30);
        unk3B8[i].unkC = 1.0f;
        unk68.fn_8001CE54();
    }
    // Picks a new point for the computer to go to, inside the play area
    void fn_pickTarget();

    // Runs the object's script function with the given name, with up to two objects
    void fn_802859BC(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b);

    // The manager, the line and the objects and parts it keeps handles to (0 if gone)
    Struct_8027FFDC* fn_80285CA0() const;
    Struct_802765C8* fn_80285CEC() const;
    Struct_80276FC0* fn_80285D24() const;
    Struct_80276FC0* fn_80285D70() const;
    Struct_80021F3C* fn_80285DBC() const;
    Struct_802B426C* fn_80285DF4() const;
    // Whether it's been off screen for a while
    bool fn_80285E40();
    // The stick, whether the button's held, and whether it's on a line
    Struct_80007C74 fn_80285EAC();
    bool fn_80285EC8() const;
    bool fn_80285EDC() const;
    // Whether it can be taken by another line
    bool fn_80285EF0();
    // Puts it on a line
    void fn_80285FF0(Struct_80021F3C* line, bool attached, bool respawn);
    // Drops it in the water
    void fn_8028628C();
    // Whether it's hooked
    bool fn_8028630C();
    // Gets hooked by o
    void fn_80286450(Struct_80021F3C* o);
    // Whether its line can be loaded again
    bool fn_8028658C();
    void fn_80286740();
    void fn_802867A8();
    bool fn_80286828();
    // How long the button's been held past the time for a full cast
    float fn_802868EC();
    bool fn_80286938();
    // Gets blown away from o
    void fn_80286A24(Struct_80021F3C* o);
    // Puts it at a point
    void fn_80286C3C(const Struct_80007C74& p);
    Struct_80007C74 fn_80286D20();
    Struct_80007C74 fn_80286D6C(const Struct_8009A2A8& bone);
    Struct_8009D394 fn_80286DD0() const;
    float fn_80286DF0() const;
    bool fn_80286DF8() const;
    // The computer's choices: whether to hold the button, and whether to go for another player
    void fn_80286E10(bool b);
    void fn_80286F00(Struct_802840BC* other);
    bool fn_80286FD4(const Struct_80007C74& p);
    int fn_80287164() const;
    int fn_8028716C();
    float fn_80287298() const;
    void fn_802872A0(const Struct_80026CAC& h);
    bool fn_802872AC();
    bool fn_802872F0();
    Struct_80276FC0* fn_802874A8() const;
    bool fn_802874F4(Struct_802840BC* other);
    void fn_80287768(const Struct_80026CAC& h);
    bool fn_80287774();
    bool fn_802877AC();
    Struct_80007C74 fn_802879E8() const;
    Struct_802840BC* fn_80287AC0() const;
    bool fn_80287B0C(Struct_80276FC0* line);
    void fn_80287CD8(const Struct_80026CAC& h);
    bool fn_80287CE4();
    Struct_80276FC0* fn_80287EB4() const;
    // Steers toward a point: how far it still is
    float fn_80287F00(const Struct_80007C74& target, const Struct_8009D394& limit, bool wave,
                      const Struct_8009D394& amp);

    // The states: entering them and every step
    void fn_8028831C();
    void fn_80288320(float dt);
    void fn_80288368();
    void fn_8028836C(float dt);
    void fn_8028840C();
    void fn_80288474(float dt);
    void fn_8028852C();
    void fn_80288594(float dt);
    void fn_802885DC();
    void fn_802885E0(float dt);
    void fn_80288A24();
    void fn_80288B18(float dt);
    void fn_80288D90();
    void fn_80288E3C(float dt);
    void fn_80289064();
    void fn_80289068(float dt);
    void fn_802890B0();
    void fn_802890E4(float dt);
    void fn_80289714();
    void fn_80289718(float dt);
    void fn_802898FC();
    void fn_80289AE8(float dt);
    void fn_80289D88();
    void fn_80289F74(float dt);
    void fn_8028A214();
    void fn_8028A29C(float dt);
    void fn_8028A2A0();
    void fn_8028A2A4(float dt);
    void fn_8028A3DC();
    void fn_8028A3E8(float dt);
    void fn_8028A6F4();
    void fn_8028A700(float dt);

    /* 0x3B8 */ Struct_8001C9D4 unk3B8[8];
    /* 0x538 */ Struct_80026CAC unk538;  // the manager
    /* 0x53C */ int unk53C;              // how long it's been off screen
    /* 0x540 */ float unk540;            // the line's z positions
    /* 0x544 */ float unk544;
    /* 0x548 */ float unk548;  // the computer's skill
    /* 0x54C */ Struct_80007C74 unk54C;  // the stick
    /* 0x558 */ float unk558;            // how long before the line can load
    /* 0x55C */ unsigned char unk55C;    // whether the button's held
    /* 0x560 */ float unk560;            // how long it has been, and was before
    /* 0x564 */ float unk564;
    /* 0x568 */ Struct_80026CAC unk568;  // its line
    /* 0x56C */ Struct_80026CAC unk56C;  // the line that hooked it
    /* 0x570 */ int unk570;
    /* 0x574 */ Struct_80007C74 unk574;  // its velocity
    /* 0x580 */ float unk580;            // how long it's still paddling
    /* 0x584 */ bool unk584;             // whether it's treading water
    /* 0x588 */ float unk588;            // how long it has been in the state
    /* 0x58C */ bool unk58C;             // whether it's paused
    /* 0x590 */ Struct_80026CAC unk590;  // what holds it
    /* 0x594 */ bool unk594;
    /* 0x598 */ int unk598;  // what the computer's doing (-1 nothing)
    /* 0x59C */ float unk59C;
    /* 0x5A0 */ float unk5A0;
    /* 0x5A4 */ Struct_80026CAC unk5A4;  // the line it's going for
    /* 0x5A8 */ Struct_80026CAC unk5A8;  // the other player
    /* 0x5AC */ Struct_80026CAC unk5AC;  // the other line
    /* 0x5B0 */ float unk5B0;            // the computer's wobble
    /* 0x5B4 */ Struct_80007C74 unk5B4;  // where the computer's going
    /* 0x5C0 */ bool unk5C0;             // whether it's dodging a sea mine
    /* 0x5C4 */ float unk5C4;
    /* 0x5C8 */ Struct_80026CAC unk5C8;  // the player it's chasing
    /* 0x5CC */ bool unk5CC;
};

inline void Struct_802840BC::fn_pickTarget()
{
    // From the play area's top left and bottom right corners
    Struct_80007C74 lo, hi;
    const Struct_80007C74& topLeft = fn_partOf<Struct_8027FFDC>(unk538)->fn_802812A4();
    lo.x = topLeft.x;
    hi.y = topLeft.y;
    const Struct_80007C74& bottomRight = fn_partOf<Struct_8027FFDC>(unk538)->fn_802812C0();
    lo.y = bottomRight.y;
    hi.x = bottomRight.x;
    unk5B4 = Struct_80007C74(fn_randRange(lo.x + 0.1f * (hi.x - lo.x), hi.x - 0.1f * (hi.x - lo.x)),
                             fn_randRange(hi.y - 0.2f * (hi.y - lo.y), lo.y + 0.2f * (hi.y - lo.y)), unk544);
}
// Makes a player's part for o from its data
Struct_802840BC* fn_80285450(Struct_80021F3C* o, Struct_80022270* data);
// Registers the scripts' functions for it
void fn_8028AE20(gmMachine* a_machine);

#endif
