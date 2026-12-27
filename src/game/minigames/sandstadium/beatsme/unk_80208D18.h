#ifndef GAME_UNK_80208D18_H
#define GAME_UNK_80208D18_H

#include "engine/objects/unk_80027A14.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/util/unk_8009A140.h"
#include "engine/unk_types.h"
#include "engine/util/unk_8020D7B0.h"

// Beats Me: The beat match's tracks (unk_80208D18.cpp): the events a song's track holds, who
// listens to them, and the object the beat match runs on. The names are made up.

class Struct_80209CBC;

// An event on a track: what it is, when, and who has hit it
struct Struct_80209784 {
    Struct_80209784() {}
    Struct_80209784(int type, float time);
    // Clears who has hit it
    void fn_8020979C();
    // Marks it hit by the players in mask (and hit well, if b)
    void fn_802097AC(unsigned int mask, bool b);
    // Whether all the players in mask have hit it
    bool fn_802097D0(unsigned int mask) const;

    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

// Something a track tells about the events it passes
class Struct_80208C28 {
public:
    virtual void fn_vt08(Struct_80209784* e) = 0;
    // 0x80208C70
    virtual void fn_vt0C(Struct_80209784* e) {}
    // 0x80208C28
    virtual ~Struct_80208C28() {}
};

// The object a beat match runs on (type 0x6B): its mode part is the beat match
class Struct_80208D18 : public Struct_80027A14 {
public:
    Struct_80208D18(const Struct_80026CAC& h);
    virtual ~Struct_80208D18();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x80209A80
    virtual unsigned int fn_vt44() { return 0x6B; }

    // Its mode part
    Struct_80209CBC* fn_80208E54();
};

// Where a track has got to: the time and the next event
struct Struct_80209014_Cursor {
    // Inline; only used by the track
    Struct_80209014_Cursor() : unk0(0.0f), unk4(0) {}
    /* 0x00 */ float unk0;
    /* 0x04 */ unsigned int unk4;
};

// A track of events
class Struct_80209014 {
public:
    Struct_80209014();

    // How long a beat is
    float fn_beatLength() const { return unk38; }
    // Whether it's over
    bool fn_80208EC0();
    // The time left to its end
    float fn_80208F34();
    // Its last event (0 if it has none)
    Struct_80209784* fn_80208F70();
    // Goes back to the start
    void fn_80208F98();
    // Finds the shortest time between events (and drops them all if they're out of order)
    void fn_802090E8();
    // The next event (0 at the end)
    Struct_80209784* fn_802091C0();
    // Adds or removes a listener
    void fn_802091E8(Struct_80208C28& l, bool add);
    // Moves on by dt
    void fn_80209338(float dt);
    // Moves a cursor on by dt, telling the listeners about the events passed
    void fn_80209364(float dt, float* time, unsigned int* index, int mode) const;

    // Puts the events of the given type near the time (ahead of now) into out
    void fn_80209484(int type, Struct_80009A94<Struct_80209784*>* out, float ahead, float window);
    void fn_80209658(int type, float time);
    void fn_802096E0(float length);
    void fn_802096E8(unsigned int mask, bool on);
    void fn_80209710(unsigned int n);
    // Its events
    const Struct_80009A94<Struct_80209784>& fn_events() const { return unk24; }

    /* 0x00 */ Struct_80209014_Cursor unk0;
    /* 0x08 */ Struct_80209014_Cursor unk8;
    /* 0x10 */ Struct_80009A94<Struct_80208C28*> unk10;
    /* 0x20 */ unsigned int unk20;  // the players it needs
    /* 0x24 */ Struct_80009A94<Struct_80209784> unk24;
    /* 0x34 */ float unk34;  // its length
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ Struct_8009A2A8 unk40;
};

// A table of sixteen buckets: a track's index by its name
struct Struct_8020D6B0 : public Struct_8020D7B0<int> {
    // 0x8020D6B0
    Struct_8020D6B0() : Struct_8020D7B0<int>(16) {}
};

// Compares two events' times (for qsort)
int fn_80208E5C(const void* a, const void* b);
int fn_80208E94(const Struct_80209784* const& a, const Struct_80209784* const& b);

#endif
