#ifndef ENGINE_UNK_80047788_H
#define ENGINE_UNK_80047788_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/physics/unk_80008514.h"
#include "engine/sound/unk_8007490C.h"
#include "engine/sound/unk_8004C728.h"
#include "engine/util/unk_8020D7B0.h"
#include "gmVariable.h"
#include <new>

class gmUserObject;
class gmMachine;

// The sounds (unk_80047788.cpp): the sounds playing, the objects' sound
// parts, the world's sound manager, and the scripts' functions for them. Placeholder names
// throughout.

// A sound playing (or waiting to be heard)
class Struct_800477D4 : public Struct_80008A8C {
public:
    Struct_800477D4();
    virtual ~Struct_800477D4();

    // Sets it up to play the sound with the given name (waiting until it's heard if delayed)
    bool fn_8004785C(const Struct_8009A2A8& name, bool delayed, bool x, float start);
    // Starts it playing
    bool fn_80047974(float start);
    // Stops it (fading out over fade), keeping it waiting if keep
    void fn_80047AB4(float fade, bool keep);
    // Pauses and resumes it
    void fn_80047BA4();
    void fn_80047BE8();
    // Its pitch and volume, and its level
    void fn_80047C2C(float pitch);
    void fn_80047C7C(float volume);
    void fn_80047CC4(float level);
    // The user object scripts see it as
    gmUserObject* fn_80047D00();
    // Its voice is done
    void fn_80047D4C(Struct_80071684_Playing* voice, int x);
    // Moves it (to where it's heard from), and sets how fast it moves
    void fn_setPosition(const Struct_80007C74& p) {
        unk1D = true;
        unk20 = p;
        if (unk10 != 0) {
            lbl_804E6758->fn_vt38(unk10, &p);
        }
    }
    void fn_setVelocity(const Struct_80007C74& v) {
        unk1E = true;
        if (unk10 != 0) {
            lbl_804E6758->fn_vt48(unk10, &v);
        }
    }
    // Sets the pitch added to its own
    void fn_addPitch(float pitch) {
        unk30 = pitch;
        if (unk10 != 0) {
            lbl_804E6758->fn_vt2C(unk10, unk2C + unk30);
        }
    }
    // Sets its reverb
    void fn_setReverb(int n, float a, float b, float c) {
        unk40 = n;
        if (n > 0) {
            unk44 = a;
            unk48 = b;
            unk4C = c;
        }
        if (unk10 != 0) {
            lbl_804E6758->fn_vt58(unk10, n, a, b, c);
        }
    }
    // Has done called with data when it's over
    void fn_whenDone(void (*done)(Struct_800477D4*, void*, int), void* data) {
        unk54 = done;
        unk58 = data;
    }
    // Whether it's playing (it is while paused)
    bool fn_isPlaying() const { return unk15 || unk3C > 0; }

    /* 0x0C */ Struct_8009A2A8 unkC;
    // Its voice (0 if none)
    /* 0x10 */ Struct_80071684_Playing* unk10;
    // Whether it's playing, paused, waiting to be heard, and the sound's flags
    /* 0x14 */ bool unk14;
    /* 0x15 */ bool unk15;
    /* 0x16 */ bool unk16;
    /* 0x17 */ bool unk17;
    /* 0x18 */ bool unk18;
    /* 0x19 */ bool unk19;
    /* 0x1A */ bool unk1A;
    /* 0x1B */ bool unk1B;
    /* 0x1C */ bool unk1C;
    // Whether it has a position, and a velocity
    /* 0x1D */ bool unk1D;
    /* 0x1E */ bool unk1E;
    /* 0x20 */ Struct_80007C74 unk20;
    // Its pitch and the pitch added to it, its volume, and how far it's heard
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    // How many times it's been paused
    /* 0x3C */ int unk3C;
    // Its reverb
    /* 0x40 */ int unk40;
    /* 0x44 */ float unk44;
    /* 0x48 */ float unk48;
    /* 0x4C */ float unk4C;
    /* 0x50 */ gmUserObject* unk50;
    // Called when it's done
    /* 0x54 */ void (*unk54)(Struct_800477D4* s, void* data, int x);
    /* 0x58 */ void* unk58;
};

// An object's sound part (in the manager's list of them): the sounds it plays (from where it is), and the prefix of their names
class Struct_80047DF8 : public Struct_80023F8C, public Struct_80008A8C {
public:
    Struct_80047DF8() {
        unk1C.unk0 = &unk1C;
        unk1C.unk4 = &unk1C;
        Struct_80008A8C::unk4 = 0;
        Struct_80008A8C::unk0 = 0;
        unk10 = 0.0f;
    }
    // Releases it
    virtual void fn_vt0C();
    virtual ~Struct_80047DF8();
    virtual void fn_vt10(Struct_80021F3C* o);
    virtual void fn_vt18();
    virtual void fn_vt1C(bool show);

    // Plays the sound with the given name (with the part's prefix, if there's one)
    Struct_800477D4* fn_80047F68(const Struct_8009A2A8& name, bool loop, float start);
    // Stops its sounds
    void fn_800482F4();
    // Moves its sounds on (false once it has none)
    bool fn_80048390(float dt);

    // The pitch added to its sounds
    /* 0x10 */ float unk10;
    // The sound it plays when shown, and the prefix of its sounds' names
    /* 0x14 */ Struct_8009A2A8 unk14;
    /* 0x18 */ Struct_8009A2A8 unk18;
    // Its sounds
    /* 0x1C */ Struct_80008A8C unk1C;
};

// A sound waiting to be played (when there's room)
struct Struct_8004C6A8 : public Struct_80008A8C {
    // 0x8004C6A8
    Struct_8004C6A8(Struct_8009A2A8 name, float time, int priority, const Struct_80007C74* pos)
        : unk8(name) {
        unkC = time;
        unk10 = priority;
        unk14 = *pos;
    }

    /* 0x08 */ Struct_8009A2A8 unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ Struct_80007C74 unk14;
};

// How many times a sound has played, and when it last did
struct Struct_8004CB30_Value {
    Struct_8004CB30_Value() {}
    Struct_8004CB30_Value(int n, float time) {
        unk0 = n;
        unk4 = time;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
};

// The world's sound manager: the sounds playing, the listeners, and the sounds waiting
// A list's head: empty, it links to itself
struct Struct_800489D8_List : Struct_80008A8C {
    Struct_800489D8_List() {
        unk0 = this;
        unk4 = this;
    }
};

class Struct_800489D8 {
public:
    Struct_800489D8();
    virtual ~Struct_800489D8();

    // Moves the sounds on
    void fn_80048CC4(float dt);
    void fn_80048DAC();
    void fn_80048E54(Struct_80047DF8* p);
    Struct_800477D4* fn_80048E90();
    void fn_80048F74(Struct_800477D4* s);
    // Plays a sound (not from anywhere)
    Struct_800477D4* fn_80048FD4(const Struct_8009A2A8& name, bool loop, float start);
    void fn_800491BC();
    bool fn_80049338(const Struct_8009A2A8& name, int priority, const Struct_80007C74* pos);
    void fn_80049564(const Struct_8009A2A8& name, int priority, float wait, const Struct_80026CAC* h);
    void fn_80049830(const Struct_8004C728& names, int priority, float wait, const Struct_80026CAC* h);
    // Stops every sound, pauses them (all, or only the pausable ones), and resumes them
    void fn_80049AC8();
    void fn_80049D3C(bool all);
    void fn_8004A040();
    void fn_8004A2E4(float volume);
    void fn_8004A318();
    // Adds a listener
    void fn_8004A364(const Struct_80007BC8* m);
    // Whether pos is heard by a listener within radius, and where it sounds from
    bool fn_8004A488(float radius, const Struct_80007C74* pos);
    Struct_80007C74 fn_8004A514(float radius, const Struct_80007C74* pos);

    /* 0x04 */ float unk4;
    // The volume
    /* 0x08 */ float unk8;
    /* 0x0C */ RwV3d unkC;
    /* 0x18 */ Struct_80009A94<Struct_80007BC8> unk18;
    // The free sounds and their pool
    /* 0x28 */ Struct_800087C8 unk28;
    // The sound parts, the sounds not from anywhere, the music, and the sounds waiting
    /* 0x40 */ Struct_800489D8_List unk40;
    /* 0x48 */ Struct_800489D8_List unk48;
    /* 0x50 */ int unk50;
    /* 0x54 */ Struct_800489D8_List unk54;
    /* 0x5C */ Struct_800489D8_List unk5C;
    // How often each sound has played
    /* 0x64 */ Struct_8020D7B0<Struct_8004CB30_Value> unk64;
};

// A sound's done callback: clears the pointer to the sound that data points at
void fn_80047788(Struct_800477D4* s, void* data, int x);

// The scripts' type for the sounds
extern gmType lbl_804E67B8;

#endif
