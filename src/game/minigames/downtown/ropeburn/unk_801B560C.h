#ifndef GAME_UNK_801B560C_H
#define GAME_UNK_801B560C_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"

class gmMachine;

// Rope Burn: The winch puzzle's manager part (unk_801B560C.cpp): it keeps the batteries, the
// sockets and winches they go on, and the two players, with the scripts' functions for registering
// batteries. Placeholder names throughout.

// One battery: its object, where it is (0 on the floor, 1 carried, 2 in a socket), who has it and
// the bone it's on, the place it's put back to, and its colour
struct Struct_801B5F90 {
    // Set up as it's registered
    Struct_801B5F90() {
        // NON-MATCHING: first draft
        unk0 = (Struct_80021F3C*)0;
        unk4 = 0;
        unk8 = (Struct_80021F3C*)0;
        unkC = "";
        unk10 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unk1C = 0;
    }

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ Struct_80026CAC unk8;
    /* 0x0C */ Struct_8009A2A8 unkC;
    /* 0x10 */ Struct_80007C74 unk10;
    /* 0x1C */ int unk1C;
};

// What the manager part is made from
struct Struct_801B5690_Data : public Struct_80027AC4 {
    // The names of a socket's winch and of the socket itself
    struct Socket {
        /* 0x00 */ const char* unk0;
        /* 0x04 */ const char* unk4;
    };

    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ Socket unk84[4];
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ const char* unkB0;
    /* 0xB4 */ const char* unkB4;
};

// The winches, their sockets and the players' starting places, with their sizes
struct Struct_801B5690_Places {
    Struct_801B5690_Places();

    /* 0x00 */ float unk0;  // how high a carried battery is kept
    /* 0x04 */ float unk4;  // a battery's radius
    /* 0x08 */ const char* unk8[4];  // the sockets' names
    /* 0x18 */ Struct_80026CAC unk18[4];  // the sockets
    /* 0x28 */ const char* unk28[4];  // the winches' names
    /* 0x38 */ Struct_80026CAC unk38[4];  // the winches
    /* 0x48 */ int unk48[4];  // the colour each socket takes
    /* 0x58 */ float unk58;  // how near a battery is picked up from
    /* 0x5C */ float unk5C;  // how near a socket is reached from
    /* 0x60 */ float unk60;  // the radius of the starting places
    /* 0x64 */ const char* unk64[2];  // the starting places' names
    /* 0x6C */ Struct_80007C74 unk6C[2];  // the starting places
    /* 0x84 */ float unk84;  // the floor's width
};

// The manager part
class Struct_801B5690 : public Struct_8002CE84 {
public:
    Struct_801B5690();
    virtual ~Struct_801B5690();
    // Releases it (and frees the batteries)
    virtual void fn_vt0C();
    // Finds the sockets, winches and places by name
    virtual bool fn_vt14();
    // 0x801B5AC4
    virtual void fn_vt18() {}
    // Steps the batteries on
    virtual void fn_vt2C(float dt);

    // Adds a player
    void fn_801B5AE8(Struct_80021F3C* player);
    // The other player
    Struct_80021F3C* fn_801B5B38(Struct_80021F3C* o);
    void fn_801B5BA4(float dt);
    // The nearest battery on the floor o could pick up, of the colour (-1 for any)
    Struct_80021F3C* fn_801B5CE8(Struct_80021F3C* o, int colour);
    // o picks the battery up: its colour, or -1 if it can't be
    int fn_801B5ED0(Struct_80021F3C* o, const char* bone, Struct_80021F3C* battery);
    void fn_801B5F90(Struct_801B5F90* b, Struct_80021F3C* holder, const char* bone);
    // o puts down the battery it has, into a socket or onto the floor (false if it can't)
    bool fn_801B5FE4(Struct_80021F3C* o, Struct_80007C74& pos, Struct_80021F3C** winch);
    // Keeps a carried or socketed battery in place
    void fn_801B691C(float dt, Struct_801B5F90* b, Struct_80021F3C* battery);
    void fn_801B6BB8(float dt, Struct_801B5F90* b, Struct_80021F3C* battery);
    // Calls o's script function, with no parameters or with a socket's number
    void fn_801B6D2C(const char* name, Struct_80021F3C* o);
    void fn_801B6F54(const char* name, Struct_80021F3C* o, int socket);
    // Pushes o out of the players' starting place on pos' side
    void fn_801B71A4(Struct_80021F3C* o, Struct_80007C74& pos);
    // The two winches on pos' side (or the other side), and their colours
    void fn_801B73B4(Struct_80007C74 pos, Struct_80021F3C** first, Struct_80021F3C** second, bool same,
                     int* firstColour, int* secondColour);
    // Where the socket of the winch is (false if it's not one of them)
    bool fn_801B7518(Struct_80021F3C* winch, Struct_80007C74* out);
    // The nearest battery of the colour on the floor
    Struct_80021F3C* fn_801B75D0(const Struct_80007C74* pos, int colour);
    // A clear place on the floor to put a battery back (false if there's none)
    bool fn_801B77B0(Struct_80007C74* out, const Struct_80007C74& pos);

    // The battery o is carrying (0 if none)
    Struct_801B5F90* fn_findHeld(Struct_80021F3C* o) {
        // NON-MATCHING: first draft
        Struct_801B5F90* held = 0;
        for (unsigned int i = 0; i < unkBC.unk4; i++) {
            Struct_801B5F90* b = unkBC.unk0[i];
            if (fn_getObject(b->unk8) == o) {
                held = b;
                break;
            }
        }
        return held;
    }

    /* 0x28 */ Struct_801B5690_Places unk28;
    /* 0xB0 */ Struct_80026CAC unkB0[2];  // the players
    /* 0xB8 */ int unkB8;  // how many players
    /* 0xBC */ Struct_80009A94<Struct_801B5F90*> unkBC;
};

// The manager part of o, set up from its data
Struct_801B5690* fn_801B5690(Struct_80021F3C* o, Struct_801B5690_Data* data);
// Registers the scripts' functions for it
void fn_801B80D4(gmMachine* a_machine);

#endif
