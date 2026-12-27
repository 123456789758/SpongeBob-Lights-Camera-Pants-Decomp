#ifndef GAME_UNK_80190E74_H
#define GAME_UNK_80190E74_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BA64.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017F308.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80187194.h"

// Jellyfish Jamboree: The whirlpool part (unk_80190E74.cpp): it pulls the players and jellyfish
// near it in, spins them round and flings them out. Placeholder names throughout.

class gmMachine;
class Struct_80187194;
class Struct_8019D108;

// A vector that starts at zero
struct Struct_80190E74_Axis : public Struct_80007C74 {
    Struct_80190E74_Axis() { x = y = z = 0.0f; }
    using Struct_80007C74::operator=;
};

// The whirlpool part
class Struct_80190E74 : public Struct_8002CE84 {
public:
    // (inlined in the factory: it has no address of its own)
    Struct_80190E74() : Struct_8002CE84(0, 4, 0), unk38(0.0f), unk3C(true), unk3D(false),
        unk40(0.0f), unk44(0.0f), unk48(0.0f), unk4C(0.0f), unk50(0.0f), unk54(0.0f),
        unk58(0.0f), unk5C(0.0f), unk60(0.0f), unk64(0.0f), unk68(0.0f), unk6C(0.0f),
        unk70(0.0f), unk74(0.0f), unk78(0.0f), unk7C(0.0f), unk80(0.0f), unk84(0.0f),
        unk88(0.0f), unk98(0.0f), unk9C(0.0f) {
        unk30 = 0;
        unk28 = 0.0f;
        unk2C = 0.4f;
    }
    virtual ~Struct_80190E74();
    virtual void fn_vt2C(float dt);
    // Shows the object again
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // Reads its properties
    virtual void fn_vt40();
    virtual void fn_vt18();

    // Ends it early
    void fn_80191064();
    // Grows it towards its full size (inline)
    void fn_grow(float dt);
    // The catch radius
    float fn_80191B70() const;
    // The catch radius for o
    float fn_80191B78(Struct_80021F3C* o) const;
    // The catch radius for a player
    float fn_80191BE4(Struct_80187194* p) const;
    // The catch radius at t of its range
    float fn_80191C1C(float t) const;
    // How much the spinning radius changes a second (at random)
    float fn_randomChange() const;
    // Pulls a caught o round
    void fn_80191C3C(Struct_80021F3C* o, Struct_8019D108* caught, float dt);
    // Moves a caught player, and a caught jellyfish
    void fn_80192220(Struct_80021F3C* o, Struct_8019D108* caught, Struct_80007C74 vel, bool out,
                     float dt, float closeness);
    void fn_8019259C(Struct_80021F3C* o, Struct_8019D108* caught, Struct_80007C74 vel, bool out,
                     float dt, float closeness);
    // Whether to fling o out now (finding the way dir if it isn't blocked)
    bool fn_80192D70(Struct_80021F3C* o, const Struct_80007C74* pos, Struct_8019D108* caught,
                     Struct_80007C74 dir);
    // Whether the way out from pos towards dir is clear
    bool fn_80192FF0(const Struct_80007C74* pos, const Struct_80007C74* dir);
    // The manager object (0 if none)
    Struct_80021F3C* fn_801931E8();
    // Catches and moves a jellyfish or a player (T is its part), at distSq (squared) from it
    template <class T>
    void fn_801932F8(Struct_80021F3C* o, float distSq, float dt);

    /* 0x28 */ float unk28;  // how long it's been there
    /* 0x2C */ float unk2C;  // the spinning radius
    /* 0x30 */ int unk30;  // how many it has flung out
    /* 0x34 */ bool unk34;  // its time has just run out
    /* 0x38 */ float unk38;  // how much it has grown
    /* 0x3C */ bool unk3C;
    /* 0x3D */ bool unk3D;  // fully grown
    /* 0x40 */ float unk40;  // entry radius
    /* 0x44 */ float unk44;  // threshold hysteresis
    /* 0x48 */ float unk48;  // shrink rate
    /* 0x4C */ float unk4C;  // spin radius rate of change
    /* 0x50 */ float unk50;  // spin radius min
    /* 0x54 */ float unk54;  // spin radius max
    /* 0x58 */ float unk58;  // circle force
    /* 0x5C */ float unk5C;  // pull force
    /* 0x60 */ float unk60;  // player speed multiplier
    /* 0x64 */ float unk64;  // player exit speed multiplier
    /* 0x68 */ float unk68;  // player exit speed min
    /* 0x6C */ float unk6C;  // jellyfish speed multiplier
    /* 0x70 */ float unk70;  // jellyfish exit speed multiplier
    /* 0x74 */ float unk74;  // jellyfish exit speed min
    /* 0x78 */ float unk78;  // jellyfish exit deceleration
    /* 0x7C */ float unk7C;  // lifetime
    /* 0x80 */ float unk80;  // origin y offset
    /* 0x84 */ float unk84;  // jellyfish caught spin speed
    /* 0x88 */ float unk88;  // jellyfish spin acceleration
    /* 0x8C */ Struct_80190E74_Axis unk8C;  // jellyfish spin axis
    /* 0x98 */ float unk98;  // whirlpool time
    /* 0x9C */ float unk9C;  // exit block check radius
    /* 0xA0 */ Struct_80009A94<Struct_80026CAC> unkA0;
    /* 0xB0 */ Struct_80026CAC unkB0;  // the manager object
};

// Makes a whirlpool part for o
Struct_80190E74* fn_80190EF8(Struct_80021F3C* o, Struct_80022270* data);
// Registers the whirlpool's script functions (there are none)
void fn_801932D4(gmMachine* a_machine);

// The part of a jellyfish and of a player, the state of being caught it has, and whether it lets o
// catch it (or, with on false, go on having it)
template <class T>
inline T* fn_partOf(Struct_80021F3C* o);
template <>
inline Struct_8017F308* fn_partOf<Struct_8017F308>(Struct_80021F3C* o)
{
    return fn_8017BA3C(o);
}
template <>
inline Struct_80187194* fn_partOf<Struct_80187194>(Struct_80021F3C* o)
{
    return fn_8017BFB4(o);
}
inline Struct_8019D108* fn_caughtOf(Struct_8017F308* p)
{
    Struct_8019D108* c = &p->unk88;
    return c;
}
inline Struct_8019D108* fn_caughtOf(Struct_80187194* p)
{
    Struct_8019D108* c = &p->unk610;
    return c;
}
inline bool fn_catch(Struct_8017F308* p, Struct_80021F3C* o, bool on, float dt)
{
    return p->fn_801839FC(o, on, dt);
}
inline bool fn_catch(Struct_80187194* p, Struct_80021F3C* o, bool on, float dt)
{
    return p->fn_80188D4C(o, on, dt);
}

// Whether it's o that has caught it
inline bool fn_isCaughtBy(Struct_8019D108* caught, Struct_80021F3C* o)
{
    return caught->fn_8019D194() == o;
}

// 0x801932F8, 0x80193470
template <class T>
void Struct_80190E74::fn_801932F8(Struct_80021F3C* o, float distSq, float dt)
{
    float radius = fn_80191B78(o);
    float hysteresis = unk44;
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    Struct_8019D108* caught = fn_caughtOf(fn_partOf<T>(o));
    float outer = radius + hysteresis;
    if (distSq >= outer * outer || (unk28 > unk7C && !unk34)) {
        fn_catch(fn_partOf<T>(o), self, false, dt);
        return;
    }
    if (distSq <= radius * radius || fn_isCaughtBy(caught, Struct_80023F8C::unk4)) {
        if (fn_catch(fn_partOf<T>(o), self, true, dt)) {
            fn_80191C3C(o, caught, dt);
        }
    }
}

#endif
