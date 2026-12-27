#ifndef GAME_UNK_800BE874_H
#define GAME_UNK_800BE874_H

#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/unk_types.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/sound/unk_8004C728.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/util/unk_8009A140.h"
#include "game/players/unk_800C25D8.h"
#include "game/system/unk_800CACC4.h"
#include <math.h>
#include <new>

// The characters' behaviour part (unk_800BE874.cpp): the base of the player-like characters' parts.
// It keeps the animation controller and the animations they blend, the invincibility timer and
// blinking, the toon effects the animations' events start, the rumble curves and the probes that
// look for walls around the character. Placeholder names throughout.

class gmMachine;
class gmThread;
class Struct_8002A578;
class Struct_800146B8;
class Struct_80022270;

// The object the part is in, as the part sees it: it has a float at 0x74 (0 while it can be hurt)
struct Struct_800BE874_Object : public Struct_80021F3C {
    /* 0x70 */ int unk70;
    /* 0x74 */ float unk74;
};

// What the part's made from (the object type's data): only what's read is named
struct Struct_800BEBE8_Data {
    /* 0x00 */ char unk0[0x78];
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ int unk84;
    /* 0x88 */ int unk88;
    /* 0x8C */ float unk8C;
    // The names of the five rumble curves
    /* 0x90 */ const char* unk90[5];
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ float unkB0;
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ const char* unkB8;
    /* 0xBC */ const char* unkBC;
    /* 0xC0 */ bool unkC0;
};

// A line of effects to try: two names, and the next and previous in the line
struct Struct_800C0E28_Pair {
    Struct_800C0E28_Pair() {}
    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ Struct_8009A2A8 unk4;
    /* 0x08 */ Struct_800C0E28_Pair* unk8;
    /* 0x0C */ Struct_800C0E28_Pair* unkC;
};

// The line (the first and the last)
struct Struct_800C0E28_List {
    /* 0x00 */ Struct_800C0E28_Pair* unk0;
    /* 0x04 */ Struct_800C0E28_Pair* unk4;
};

// One of the effects an event can start: what it's called, the bone it goes on, how long it
// lasts and how likely it is
struct Struct_800C0C10 {
    Struct_800C0C10() : unk8(0.0f), unkC(1.0f) {}
    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ Struct_8009A2A8 unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
};

// One in a list: the previous and the next
struct Struct_800C28CC_Entry : public Struct_800C0C10 {
    /* 0x10 */ Struct_800C28CC_Entry* unk10;
    /* 0x14 */ Struct_800C28CC_Entry* unk14;
};

// A list of effects: the first and the last. A copy has its own entries
struct Struct_800C28CC_List {
    Struct_800C28CC_List() { unk0 = unk4 = 0; }
    ~Struct_800C28CC_List() { fn_clear(); }
    Struct_800C28CC_List& operator=(const Struct_800C28CC_List& list) {
        fn_clear();
        for (Struct_800C28CC_Entry* e = list.unk0; e != 0; e = fn_next(e)) {
            *fn_add() = *e;
        }
        return *this;
    }
    // The one after e
    static Struct_800C28CC_Entry* fn_next(Struct_800C28CC_Entry* e) {
        if (e != 0) {
            e = e->unk14;
        }
        return e;
    }
    // How many there are
    unsigned int fn_count() const {
        unsigned int n = 0;
        for (Struct_800C28CC_Entry* e = unk0; e != 0; e = e->unk14) {
            n++;
        }
        return n;
    }
    // How likely they all are together
    float fn_total() const {
        float total = 0.0f;
        for (Struct_800C28CC_Entry* e = unk0; e != 0; e = fn_next(e)) {
            total += e->unkC;
        }
        return total;
    }
    // Adds n at the end
    void fn_link(Struct_800C28CC_Entry* n) {
        if (unk4 == 0) {
            unk0 = unk4 = n;
            n->unk10 = n->unk14 = 0;
        } else {
            unk4->unk14 = n;
            n->unk10 = unk4;
            n->unk14 = 0;
            unk4 = n;
        }
    }
    // Adds an empty one at the end, and a copy of e
    Struct_800C0C10* fn_add() {
        Struct_800C28CC_Entry* n =
            new (fn_alloc<Struct_800C28CC_Entry>()) Struct_800C28CC_Entry;
        Struct_800C0C10* value = n;
        fn_link(n);
        return value;
    }
    void fn_add(const Struct_800C0C10& e) {
        Struct_800C28CC_Entry* n =
            new (fn_alloc<Struct_800C28CC_Entry>()) Struct_800C28CC_Entry;
        *static_cast<Struct_800C0C10*>(n) = e;
        fn_link(n);
    }
    // Empties it
    void fn_clear() {
        Struct_800C28CC_Entry* e = unk0;
        while (e != 0) {
            Struct_800C28CC_Entry* next = e->unk14;
            e->~Struct_800C28CC_Entry();
            fn_80095A24(e);
            e = next;
        }
        unk0 = unk4 = 0;
    }
    /* 0x00 */ Struct_800C28CC_Entry* unk0;
    /* 0x04 */ Struct_800C28CC_Entry* unk4;
};

// The effects an event can start (how likely they all are together, and whether they're attached)
struct Struct_800C2814_List : public Struct_800C28CC_List {
    Struct_800C2814_List() : unk8(0.0f), unkC(false) {}
    Struct_800C2814_List& operator=(const Struct_800C2814_List& list) {
        Struct_800C28CC_List::operator=(list);
        unk8 = list.unk8;
        unkC = list.unkC;
        return *this;
    }
    /* 0x08 */ float unk8;
    /* 0x0C */ bool unkC;
};

// An object that's lit up because the character's near it: which, the look it was last near in, and
// how far it's faded in
struct Struct_800BE874_Attached {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ float unk8;
};

// The effect kept on the character
struct Struct_800BE874_Effect {
    Struct_800BE874_Effect() {
        unk0 = 0;
        unkA = false;
        unk8 = true;
        unk9 = false;
        unk4 = -1;
        unkC = 0.0f;
    }
    // Which, the bone it's on, whether there is one, and how long it's been there
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ bool unk8;
    /* 0x09 */ bool unk9;
    /* 0x0A */ bool unkA;
    /* 0x0C */ float unkC;
};

// A move of the character from one place to another
struct Struct_800BE874_Move {
    Struct_800BE874_Move() {
        unk0.x = unk0.y = unk0.z = 0.0f;
        unkC.x = unkC.y = unkC.z = 0.0f;
        unk18 = 0.0f;
        unk1C = 1.0f;
        unk20 = 0.0f;
        unk24 = 1.0f;
    }
    // The places, how far along it is, how long it takes, the easing and the scale
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
};

// What it needs to steer round the things in its way
struct Struct_800BE874_Steer {
    Struct_800BE874_Steer() {
        unk10 = -1.0f;
        unk14 = 0.0f;
        unkC = false;
        unk24 = -1.0f;
    }
    // The place its mover was given and whether that has to be put back, the size of the probes and
    // how far off the ground they're cast, the place it's easing to and how long it goes on easing
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ bool unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ Struct_80007C74 unk18;
    /* 0x24 */ float unk24;
};

class Struct_800BE874 : public Struct_8002CE84 {
public:
    Struct_800BE874();
    virtual ~Struct_800BE874();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();
    // Whether it can't be hurt, and whether it's steered by a pad
    // 0x800C26D8
    virtual bool fn_vt44() {
        return fn_object()->unk74 == 0.0f;
    }
    // 0x800C26F4
    virtual bool fn_vt48() {
        bool r = false;
        if (unk148 >= 0 && !fn_vt44()) {
            r = true;
        }
        return r;
    }
    // The animation controller's blend time and speed
    // 0x800C26D0
    virtual float fn_vt4C() {
        return 0.1f;
    }
    // 0x800C26C8
    virtual float fn_vt50() {
        return 0.1f;
    }
    // Its animations (and how many)
    // 0x800C26B8
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 0;
        return 0;
    }
    // Called by the animation controller before an animation is taken out
    // 0x800C26B4
    virtual void fn_vt58() {}
    // Called with each event an animation passes
    virtual void fn_vt5C(Struct_8001C9D4* s, const char* event);
    // 0x800C2748
    virtual void fn_vt60() {}
    // Puts an effect on the character, and keeps it there; takes one off
    virtual void fn_vt64(Struct_80021F3C* effect, int bone, float t);
    virtual void fn_vt68(Struct_80021F3C* effect, int bone, float t, float dt);
    virtual void fn_vt6C();
    // Steps its effects on by dt
    virtual void fn_vt70(float dt);
    // Starts one of the effects in list, at random
    virtual void fn_vt74(Struct_800C2814_List* list);
    // Starts an effect
    virtual void fn_vt78(Struct_800C28CC_Entry* e, bool attach);

    // The object it's a part of
    Struct_800BE874_Object* fn_object() const {
        return static_cast<Struct_800BE874_Object*>(Struct_80023F8C::unk4);
    }

    Struct_800331EC* fn_mover() const {
        return static_cast<Struct_800331EC*>(fn_object()->unk28);
    }

    // Sets it up from its data
    void fn_800BEBE8(Struct_800BEBE8_Data* data, bool attach);
    // Blinks the object while it can't be hurt
    void fn_800BEE7C(bool b, float dt);
    // Finds what it can interact with, and lights up the nearest few
    int fn_800BEFFC(float dt);
    // Sets up the animation controller
    void fn_800BF7F4();
    // Keeps the fastest of the animations' lengths
    void fn_800BF8D8(Struct_8001C9D4* a);
    // The strength of rumble curve i at strength
    float fn_800BF968(int i, bool half, float strength);
    // Steers the camera and the mover from what the probes see
    void fn_800BFA38(Struct_800331EC* mover, bool b, float dt);
    // Gives the mover the point it's been given
    void fn_800C0580(Struct_800331EC* mover);
    // Reads the names in an event and starts the effects they give
    void fn_800C092C(Struct_8009A2A8 name, int pos, bool attach);
    // Adds the names for base to the line
    void fn_800C0E28(Struct_800C0E28_List* list, const Struct_8009A2A8& base);
    // Starts the effect with the name on the object (attached, or placed where it is)
    bool fn_800C20B8(const char* name, const char* bone, bool attach, float t);
    // Starts moving the object between two places, and steps it, and puts it in the end place
    void fn_800C21E4(const Struct_80007C74* from, const Struct_80007C74* to, float t, float scale,
                     float ease);
    bool fn_800C222C(float dt);
    void fn_800C2498();
    // Whether the invincibility time's over, and how much is left
    bool fn_timeOver() const {
        if (unk2C + unk28 >= unk30) {
            return true;
        }
        return false;
    }
    float fn_elapsed() const { return unk28; }
    float fn_timeLeft() const {
        return unk2C + unk28 >= unk30 ? 0.0f : (unk30 - unk2C) + fn_elapsed();
    }
    bool fn_invincible() const { return !fn_timeOver(); }
    // Makes it so for a while
    void fn_setInvincible(float time) {
        unk28 = 0.0f;
        unk30 = time;
    }

    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ Struct_8009A2A8 unk40;
    /* 0x44 */ Struct_80009A94<Struct_800BE874_Attached> unk44;
    // What it can interact with, how many times it's looked, how near a thing has to be to light up
    // and to interact with, and whether it looks
    /* 0x54 */ Struct_80026CAC unk54;
    /* 0x58 */ unsigned int unk58;
    /* 0x5C */ float unk5C;
    /* 0x60 */ float unk60;
    /* 0x64 */ bool unk64;
    /* 0x68 */ Struct_8001CAB8 unk68;
    /* 0x140 */ float unk140;
    /* 0x144 */ float unk144;
    /* 0x148 */ int unk148;
    /* 0x14C */ int unk14C;
    /* 0x150 */ float unk150;
    /* 0x154 */ Struct_8002A578* unk154[5];
    /* 0x168 */ float unk168[5];
    /* 0x17C */ float unk17C[5];
    /* 0x190 */ Struct_800BE874_Probe unk190[16];
    /* 0x310 */ Struct_800BE874_Steer unk310;
    /* 0x338 */ const char* unk338;
    /* 0x33C */ bool unk33C;
    /* 0x340 */ Struct_800BE874_Effect unk340;
    /* 0x350 */ Struct_800BE874_Move unk350;
    /* 0x378 */ Struct_800CAF40<Struct_800C2814_List> unk378;
    /* 0x384 */ Struct_8004C728 unk384;
    /* 0x394 */ Struct_8009A2A8 unk394;
    /* 0x398 */ bool unk398;
    /* 0x399 */ bool unk399;
};

// Reads one effect from the text, from pos on (false if it isn't one)
bool fn_800C0C10(Struct_8009A2A8& text, int* pos, Struct_800C0C10* out);
// Registers the scripts' functions for it
void fn_800C25A8(gmMachine* m);

#endif
