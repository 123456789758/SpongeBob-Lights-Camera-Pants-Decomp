#ifndef GAME_UNK_800AAD20_H
#define GAME_UNK_800AAD20_H

// The lights (unk_800AAD20.cpp and unk_800AB6D8.cpp): each light added to the world is given a slot;
// a directional light has a second one (the first lights from the front, the second from behind);
// atomics are lit by up to four. Placeholder names throughout.

struct RpLight;
struct RpAtomic;
struct RpWorld;

// A light in a slot, its second light, and whether the slot has been used since the world was set up
struct Struct_800AAF34_Slot {
    /* 0x00 */ RpLight* unk0;
    /* 0x04 */ RpLight* unk4;
    /* 0x08 */ bool unk8;
};

// The lights
class Struct_800AAF34 {
public:
    Struct_800AAF34();
    ~Struct_800AAF34();
    // Adds a light, and gives its slot (the slot itself is given back if out is set)
    unsigned char fn_800AAF34(RpLight* light, int out);
    // Takes out the light in a slot (false if there is none)
    bool fn_800AB044(unsigned char slot);
    // Sets the lights an atomic is lit by, and how strong the second ones are
    void fn_800AB124(RpAtomic* atomic);
    // Clears the lights an atomic is lit by
    void fn_800AB314(RpAtomic* atomic);
    // Whether an atomic is lit by a light with a second light
    bool fn_800AB418(RpAtomic* atomic);
    // What kind of lighting the lights in slots make: 3 an ambient and a directional one, 1 an
    // ambient one and another, 2 an ambient one and several
    int fn_800AB4D4(const unsigned char* slots, unsigned char b);
    // Makes the light in a slot the ambient one
    void fn_800AB698(unsigned char slot);

    /* 0x00 */ Struct_800AAF34_Slot unk0[255];
    /* 0xBF4 */ unsigned char unkBF4;
    /* 0xBF5 */ unsigned char unkBF5;
    /* 0xBF8 */ RpLight* unkBF8;
};

// Up to four lights by their slots (0xFF for none)
union Struct_800AAD20 {
    // Which of the four is a slot (-1 if none)
    int fn_800AAD20(unsigned char slot) const;

    /* 0x00 */ unsigned int unk0;
    /* 0x00 */ unsigned char unk0b[4];
};

// Registers the key frames' functions with RenderWare's animation (false if it can't)
bool fn_800AAC74();

#endif
