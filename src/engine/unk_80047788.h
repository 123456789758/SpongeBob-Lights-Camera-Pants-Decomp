#ifndef ENGINE_UNK_80047788_H
#define ENGINE_UNK_80047788_H

#include "engine/unk_80021BB0.h"
#include "engine/unk_80007BC8.h"
#include "engine/unk_8009597C.h"
#include "engine/unk_80008514.h"
#include "engine/unk_8007490C.h"
#include "engine/unk_8004C728.h"
#include "gmVariable.h"
#include <new>

class gmUserObject;
class gmMachine;

// The sounds (unk_80047788.cpp and unk_8004C520.cpp): the sounds playing, the objects' sound
// parts, the world's sound manager, and the scripts' functions for them. Placeholder names
// throughout.

// An iterator over a list of T (T's list node is one of its bases). Probably the same template as
// the k-d tree's iterator (Struct_80009A84, unk_80008514.h).
template <class T>
struct Struct_80049D3C_Iter {
    Struct_80049D3C_Iter() {
        unk0 = 0;
        unk4 = 0;
    }
    Struct_80049D3C_Iter(Struct_80008A8C* head) {
        Struct_80049D3C_Iter* p = this;
        p->unk0 = static_cast<T*>(head->unk0);
        p->unk4 = head;
    }
    // Through a copy of this, as the k-d tree's iterator does (it keeps the iterators on the stack)
    Struct_80049D3C_Iter& operator=(const Struct_80049D3C_Iter& it) {
        Struct_80049D3C_Iter* p = this;
        p->unk0 = it.unk0;
        p->unk4 = it.unk4;
        return *p;
    }
    // Starts it at the front of a list
    void fn_begin(Struct_80008A8C* head) {
        Struct_80049D3C_Iter* p = this;
        p->unk0 = static_cast<T*>(head->unk0);
        p->unk4 = head;
    }
    // Whether it isn't at the end
    bool fn_valid() { return unk4 != 0 && static_cast<Struct_80008A8C*>(unk0) != unk4; }
    void operator++() { unk0 = static_cast<T*>(unk0->Struct_80008A8C::unk0); }
    T* operator*() { return unk0; }

    T* unk0;
    Struct_80008A8C* unk4;
};

// A sound playing (or waiting to be heard)
class Struct_800477D4 : public Struct_80008A8C {
public:
    Struct_800477D4() {
        unk4 = 0;
        unk0 = 0;
        unk10 = 0;
        unk50 = 0;
        unk14 = false;
        unk15 = false;
        unk16 = false;
        unk17 = false;
        unk18 = false;
        unk19 = false;
        unk1A = false;
        unk1B = false;
        unk1C = 0;
        unk3C = 0;
        unk1D = false;
        unk1E = false;
        unk20.z = 0.0f;
        unk20.y = 0.0f;
        unk20.x = 0.0f;
        unk2C = 0.0f;
        unk30 = 0.0f;
        unk34 = 1.0f;
        unk38 = 0.0f;
        unk40 = 0;
        unk54 = 0;
        unk58 = 0;
    }
    virtual ~Struct_800477D4();

    // Sets it up to play the sound with the given name (waiting until it's heard if delayed)
    bool fn_8004785C(const Struct_8009A2A8& name, bool delayed, unsigned char x, float start);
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
    // Whether it's playing (it is while paused)
    bool fn_isPlaying() const { return unk15 || unk3C > 0; }

    Struct_8009A2A8 unkC;
    // Its voice (0 if none)
    Struct_80071684_Playing* unk10;
    // Whether it's playing, paused, waiting to be heard, and the sound's flags
    bool unk14;
    bool unk15;
    bool unk16;
    bool unk17;
    bool unk18;
    bool unk19;
    bool unk1A;
    bool unk1B;
    unsigned char unk1C;
    // Whether it has a position, and a velocity
    bool unk1D;
    bool unk1E;
    Struct_80007C74 unk20;
    // Its pitch and the pitch added to it, its volume, and how far it's heard
    float unk2C;
    float unk30;
    float unk34;
    float unk38;
    // How many times it's been paused
    int unk3C;
    // Its reverb
    int unk40;
    float unk44;
    float unk48;
    float unk4C;
    gmUserObject* unk50;
    // Called when it's done
    void (*unk54)(Struct_800477D4* s, void* data, int x);
    void* unk58;
};

// An object's sound part (in the manager's list of them): the sounds it plays (from where it is), and the prefix of their names
class Struct_80047DF8 : public Struct_80023F8C, public Struct_80008A8C {
public:
    Struct_80047DF8() {
        Struct_80023F8C::unk4 = 0;
        unk1C.unk0 = &unk1C;
        unk1C.unk4 = &unk1C;
        Struct_80008A8C::unk4 = 0;
        Struct_80008A8C::unk0 = 0;
        unk10 = 0.0f;
    }
    virtual ~Struct_80047DF8() {}
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt10(Struct_80021F3C* o) { Struct_80023F8C::unk4 = o; }
    virtual void fn_vt18();
    virtual void fn_vt1C(bool show);

    // Plays the sound with the given name (with the part's prefix, if there's one)
    Struct_800477D4* fn_80047F68(const Struct_8009A2A8& name, bool loop, float start);
    // Stops its sounds
    void fn_800482F4();
    // Moves its sounds on (false once it has none)
    bool fn_80048390(float dt);

    // The pitch added to its sounds
    float unk10;
    // The sound it plays when shown, and the prefix of its sounds' names
    Struct_8009A2A8 unk14;
    Struct_8009A2A8 unk18;
    // Its sounds
    Struct_80008A8C unk1C;
};

// A sound waiting to be played (when there's room)
struct Struct_8004C6A8 : public Struct_80008A8C {
    Struct_8004C6A8(const Struct_8009A2A8& name, float time, int priority, const Struct_80007C74* pos);

    Struct_8009A2A8 unk8;
    float unkC;
    int unk10;
    Struct_80007C74 unk14;
};

// How many times a sound has played, and when it last did
struct Struct_8004CB30_Value {
    int unk0;
    float unk4;
};

// A hash table of sounds by name
class Struct_8004CA68 {
public:
    struct Entry {
        Struct_8009A2A8 unk0;
        Struct_8004CB30_Value unk4;
        Entry* unkC;
    };

    Struct_8004CA68(int size);
    ~Struct_8004CA68();
    Struct_8004CB30_Value* fn_8004CB30(const Struct_8009A2A8& name);
    bool fn_8004CBE8(const Struct_8009A2A8& name, const Struct_8004CB30_Value& v);
    void fn_8004CCF4();

    Entry** unk0;
    int unk4;
    int unk8;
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
    void fn_80049564(const Struct_8009A2A8& name, int priority, const Struct_80026CAC* h, float wait);
    void fn_80049830(Struct_8004C728* names, int priority, const Struct_80026CAC* h, float wait);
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

    float unk4;
    // The volume
    float unk8;
    RwV3d unkC;
    Struct_80009A94<Struct_80007BC8> unk18;
    // The free sounds and their pool
    Struct_800087C8 unk28;
    // The sound parts, the sounds not from anywhere, the music, and the sounds waiting
    Struct_800489D8_List unk40;
    Struct_800489D8_List unk48;
    int unk50;
    Struct_800489D8_List unk54;
    Struct_800489D8_List unk5C;
    // How often each sound has played
    Struct_8004CA68 unk64;
};

// The scripts' type for the sounds
extern gmType lbl_804E67B8;

#endif
