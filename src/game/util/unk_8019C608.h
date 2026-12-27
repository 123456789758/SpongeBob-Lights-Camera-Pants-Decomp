#ifndef GAME_UNK_8019C608_H
#define GAME_UNK_8019C608_H

#include "engine/world/unk_8005C3B0.h"
#include "engine/util/unk_8009A140.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/text/unk_800A14C0.h"

// Helpers on game objects: floor heights, the collision parts, bone frames, the objects' states
// (unk_8019C608.cpp) and a small timer for one object in another's place (unk_8019D108.cpp).
// Placeholder names throughout.

struct RwFrame;
struct Struct_8000A0B4;
struct Struct_80009DAC;
class Struct_800477D4;
class Struct_8002CE84;

// A named number, as the data gives them
struct Struct_8019D054_Entry {
    /* 0x00 */ float unk0;
    /* 0x04 */ Struct_8009A2A8 unk4;
};

// The data a table of named numbers is in (only the table)
struct Struct_8019D054_Data {
    /* 0x00 */ char unk0[0x2C];
    /* 0x2C */ Struct_80009A94<Struct_8019D054_Entry> unk2C;
};

// Looks numbers up in its data by name
struct Struct_8019D054 {
    // Whether there's a number whose name starts with name, which is put in out
    bool fn_8019D054(const Struct_8009A2A8& name, float* out) const;

    /* 0x00 */ Struct_8019D054_Data* unk0;
};

// Follows one object at a time: whose it is, how long it has been there, and whether it just
// arrived or left
class Struct_8019D108 {
public:
    Struct_8019D108();
    virtual ~Struct_8019D108();

    // Its object (0 if none)
    Struct_80021F3C* fn_8019D194() const;
    // Whether it has an object, has just got one, and has just lost one
    bool fn_8019D1E8();
    bool fn_8019D22C();
    bool fn_8019D27C();
    // Forgets everything, and restarts its time
    void fn_8019D2CC();
    void fn_8019D304();
    // Called with an object that's there (on) or has left; false if it already has another
    bool fn_8019D310(Struct_80021F3C* o, float dt, bool on);
    // Whether it has an object and its time is past t
    bool fn_8019D448(float t);
    Struct_80026CAC fn_handle() const { return unk8; }
    // unk14 to unk1C as a vector (a whirlpool's way out)
    Struct_80007C74& fn_wayOut() { return *reinterpret_cast<Struct_80007C74*>(&unk14); }

    /* 0x04 */ float unk4;
    /* 0x08 */ Struct_80026CAC unk8;
    /* 0x0C */ bool unkC;
    /* 0x0D */ bool unkD;
    /* 0x0E */ bool unkE;
    /* 0x0F */ bool unkF;
    /* 0x10 */ bool unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
};

// The height of the floor under (x, z) in o's room (def if there's none)
float fn_8019C608(Struct_80021F3C* o, float x, float z, float def);
bool fn_8019C634(const Struct_80021F3C* o, float* height, float x, float z);
// The colour v gives, with alpha a
RwRGBA fn_8019C75C(const Struct_80007C74* v, unsigned char a);
// Makes an object from the data with the given name, in o's room
Struct_80021F3C* fn_8019C7C4(Struct_80021F3C* o, const char* from, bool children);
// Finds the frame's deepest child
RwFrame* fn_8019C82C(RwFrame* frame, void* data);
// The bone under the frame with the given name in o's model (-1 if none)
int fn_8019C87C(Struct_80021F3C* o, const char* name);
// The collision objects of every object but skip's that are switched on
void fn_8019C94C(Struct_80009A94<Struct_80009DAC*>* out, Struct_80026CAC skip);
// Whether h's object overlaps another object, with the way to it and its handle
bool fn_8019CA58(Struct_80026CAC h, Struct_80007C74* dir, unsigned int* other);
// The handle of the other object in a contact
Struct_80026CAC fn_8019CCF4(const Struct_8000A0B4* c, const Struct_80026CAC* h);
// Whether o's collision object (box, sphere, or a box of the given masks) is clear, giving where
// the thing it hits is
bool fn_8019CD34(Struct_80021F3C* o, Struct_80007C74* hit);
bool fn_8019CE1C(Struct_80021F3C* o, Struct_80007C74* hit);
bool fn_8019CF28(Struct_80021F3C* o, unsigned int mask58, unsigned int mask5C, Struct_80007C74* hit);
// Starts and stops updating a part
void fn_8019CFE0(Struct_8002CE84* p, bool on);
// The name of the sound s
Struct_8009A2A8 fn_8019D0E4(const Struct_800477D4* s);

#endif
