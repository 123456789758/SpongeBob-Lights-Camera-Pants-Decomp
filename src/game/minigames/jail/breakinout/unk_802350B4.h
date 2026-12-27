#ifndef GAME_UNK_802350B4_H
#define GAME_UNK_802350B4_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/util/unk_8009A140.h"
#include "engine/world/unk_8005C3B0.h"

// Breakin' Out: The manager's mode part (unk_802350B4.cpp). Placeholder names throughout.

class Struct_80225C48;
struct Struct_80009DAC;
struct Struct_8000DCDC;
class gmMachine;

// A spot a springpad can move to, taken while one is there
struct Struct_802350B4_Spot {
    Struct_802350B4_Spot() {}
    Struct_802350B4_Spot(bool used, const Struct_80007C74& pos) : unk0(used), unk4(pos) {}

    /* 0x00 */ bool unk0;              // taken
    /* 0x04 */ Struct_80007C74 unk4;   // the position
};

// A marked position and its index
struct Struct_802350B4_Mark {
    Struct_802350B4_Mark() {
        unk0.x = unk0.y = unk0.z = 0.0f;
        unkC = 0;
    }
    Struct_802350B4_Mark(const Struct_80007C74& pos, int index) : unk0(pos), unkC(index) {}

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ int unkC;
};

// Where an inmate climbs down: the position, its index and the nearest of the level's anchors
struct Struct_802350B4_Home : Struct_802350B4_Mark {
    Struct_802350B4_Home() {}
    Struct_802350B4_Home(const Struct_80007C74& pos, int index, const Struct_80026CAC& anchor)
        : Struct_802350B4_Mark(pos, index), unk10(anchor) {}

    /* 0x10 */ Struct_80026CAC unk10;
};

// How something goes round what's in its way
struct Struct_80236024_State {
    Struct_80236024_State() : unk0(0), unk4(0.0f, 0.0f, 0.0f), unk10(0.0f), unk14(0.0f), unk18(false) {
        unk30 = 0.0f;
    }

    /* 0x00 */ int unk0;                // the side it circles on (0 until picked, 1 or 2)
    /* 0x04 */ Struct_80007C74 unk4;    // where it started from
    /* 0x10 */ float unk10;             // its radius
    /* 0x14 */ float unk14;             // the radius of what's in the way
    /* 0x18 */ bool unk18;              // it is being steered
    /* 0x1C */ Struct_80009A94<Struct_80026CAC> unk1C;  // the things it has gone round
    /* 0x2C */ Struct_80026CAC unk2C;   // what it's going round
    /* 0x30 */ float unk30;             // how long it has been going round it
};

// Watches whether where something's going stays put
struct Struct_802361C0_State {
    Struct_802361C0_State()
        : unk0(0.0f, 0.0f, 0.0f), unkC(0.0f, 0.0f, 0.0f), unk18(3.4028235e38f), unk1C(0.0f),
          unk20(false) {}

    /* 0x00 */ Struct_80007C74 unk0;    // where the mover aimed
    /* 0x0C */ Struct_80007C74 unkC;    // the direction to it
    /* 0x18 */ float unk18;             // the distance to it
    /* 0x1C */ float unk1C;             // how long it has held
    /* 0x20 */ bool unk20;              // the values are set
};

// The data the manager is made from
struct Struct_802350B4_Data {
    /* 0x00 */ char unk0[0x78];
    /* 0x78 */ float unk78;             // how near a dock an inmate has to be to be collected
    /* 0x7C */ const char* unk7C;       // the names of the spots and markers
    /* 0x80 */ const char* unk80;
    /* 0x84 */ const char* unk84;
    /* 0x88 */ const char* unk88;
    /* 0x8C */ const char* unk8C;
    /* 0x90 */ const char* unk90;
    /* 0x94 */ const char* unk94;
    /* 0x98 */ const char* unk98;
    /* 0x9C */ const char* unk9C;
    /* 0xA0 */ const char* unkA0;
};

// The manager: the springpads' spots, the places the inmates climb down, and the inmates
class Struct_802350B4 : public Struct_8002CE84 {
public:
    Struct_802350B4();
    virtual ~Struct_802350B4();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // The nearest free spot of a set, taking it (0 if none)
    Struct_80007C74* fn_802356CC(const Struct_80007C74* pos, int which);
    // Frees the spot at pos
    void fn_80235768(const Struct_80007C74* pos, int which);
    // The nearest spot of the second set
    Struct_80007C74 fn_802357DC(const Struct_80007C74* pos);
    // The nearest spawn place of a set
    Struct_802350B4_Home fn_8023585C(const Struct_80007C74* pos);
    Struct_802350B4_Home fn_8023588C(const Struct_80007C74* pos);
    Struct_802350B4_Home fn_802358BC(const Struct_80007C74* pos, int which);
    // Takes the nearest marked position
    Struct_802350B4_Mark fn_80235904(const Struct_80007C74* pos);
    // Gives a marked position back
    void fn_80235940(const Struct_802350B4_Mark& mark);
    // An inmate within reach of pos, taking it off the manager's list
    Struct_80026CAC fn_802359CC(const RwV3d* pos, bool keep, bool idleOnly);
    // The springpad nearest pos that is ready
    Struct_80026CAC fn_80235C04(const Struct_80007C74* pos);
    // Whether an inmate is within reach of o
    bool fn_80235C6C(const Struct_80021F3C* o);
    // Whether the springpad h is for is ready
    static bool fn_80235CB4(const Struct_80026CAC* h, Struct_802350B4* context);
    // Counts o as rescued
    void fn_80235D20(Struct_80021F3C* o);
    // The two objects the manager names
    Struct_80026CAC fn_80235EAC();
    Struct_80026CAC fn_80235F10();
    // Where the first of them is
    const RwV3d& fn_80235F74();
    // Adds an inmate
    void fn_80235FB4(const Struct_80026CAC& h);
    // Its owner, and the squared reach
    Struct_80225C48* fn_80236630();
    float fn_80236638();
    // Hides the lights and rooms
    void fn_80237234();
    // Grows the yard's bounds to hold o
    void fn_80237310(Struct_80021F3C* o);
    // Adds o's position to a set of spots, spawn places or marks
    void fn_80237388(Struct_80021F3C* o, int which);
    void fn_80237464(Struct_80021F3C* o, int which);
    void fn_80237588(Struct_80021F3C* o);
    void fn_80237648(Struct_80021F3C* o);
    // Spawns an inmate of the given kind (0 if none is left)
    Struct_80021F3C* fn_spawn(const char* name);

    /* 0x028 */ Struct_80009A94<Struct_802350B4_Spot> unk28[2];
    /* 0x048 */ Struct_80009A94<Struct_802350B4_Home> unk48[2];
    /* 0x068 */ Struct_80009A94<Struct_802350B4_Home> unk68;
    /* 0x078 */ Struct_80009A94<Struct_802350B4_Mark> unk78;
    /* 0x088 */ Struct_80009A94<Struct_80026CAC> unk88;  // the rescued ones
    /* 0x098 */ Struct_80009A94<Struct_80026CAC> unk98;  // the inmates
    /* 0x0A8 */ int unkA8;               // how many must be rescued at once
    /* 0x0AC */ float unkAC;             // how near a dock an inmate has to be to be collected
    /* 0x0B0 */ const char* unkB0;       // the names of the spots and markers
    /* 0x0B4 */ const char* unkB4;
    /* 0x0B8 */ const char* unkB8;
    /* 0x0BC */ const char* unkBC;
    /* 0x0C0 */ const char* unkC0;
    /* 0x0C4 */ const char* unkC4;
    /* 0x0C8 */ const char* unkC8;
    /* 0x0CC */ const char* unkCC;
    /* 0x0D0 */ const char* unkD0;
    /* 0x0D4 */ const char* unkD4;
    /* 0x0D8 */ Struct_80026CAC unkD8;
    /* 0x0DC */ Struct_80026CAC unkDC;
    /* 0x0E0 */ float unkE0;             // the bounds of the yard
    /* 0x0E4 */ float unkE4;
    /* 0x0E8 */ float unkE8;
    /* 0x0EC */ float unkEC;
};

// Makes a manager for o from its data
Struct_802350B4* fn_802351B0(Struct_80021F3C* o, Struct_802350B4_Data* data);
// Steers o round what's in its way; whether there's something
bool fn_80236024(Struct_80021F3C* o, int turn, Struct_80236024_State* s, float dt);
// Whether where o's going has stayed put long enough
bool fn_802361C0(Struct_80021F3C* o, Struct_802361C0_State* s, float dt);
// The plane through the current viewport
Struct_8000DCDC fn_8023774C();
// v lifted to that plane
Struct_80007C74 fn_80237794(const Struct_80007C74& v);
// Registers the manager's script functions
void fn_80237C1C(gmMachine* a_machine);

// 0x80238130
// Fills out with the objects named prefix followed by first, first + 1, ... (digits long)
template <class T>
void fn_80238130(Struct_80009A94<T*>* out, const char* prefix, int first, int digits, bool clear) {
    if (clear) {
        out->fn_resize(0);
    }
    Struct_8009A2A8 format;
    format.fn_8009B4D8("%%s%%0%dd", digits);
    Struct_8009A2A8 name;
    for (;;) {
        name.fn_8009B4D8((const char*)format.unk0, prefix, first);
        T* o = lbl_804E67C8->fn_8005E4E0(name.unk0);
        if (o == 0) {
            break;
        }
        out->fn_80009A94(o);
        first++;
    }
}

// 0x8023826C, 0x80238394
// The entry of list nearest to pos (flat), taking it out if remove
template <class T>
T fn_8023826C(const Struct_80007C74* pos, Struct_80009A94<T>& list, bool remove) {
    unsigned int best = -1;
    float bestDist = 3.4028235e38f;
    for (unsigned int i = 0; i < list.unk4; i++) {
        Struct_80007C74 d = list.unk0[i].unk0 - *pos;
        float dist = d.x * d.x + d.z * d.z;
        if (dist < bestDist) {
            best = i;
            bestDist = dist;
        }
    }
    if (best != -1) {
        T result = list.unk0[best];
        if (remove) {
            list.fn_removeAt(best);
        }
        return result;
    }
    return T();
}

#endif
