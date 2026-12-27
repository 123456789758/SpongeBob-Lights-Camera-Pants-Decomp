#ifndef GAME_UNK_8015B4D4_H
#define GAME_UNK_8015B4D4_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/input/unk_80029550.h"
#include "game/objects/unk_80126BF0.h"

// Machine Meltdown: The machines' part (unk_8015B4D4.cpp): a machine's efficiency, how it wears out
// and is repaired, and the script's functions that read and change them. And the helpers the
// characters use to call their script's functions. The names are made up.

class gmThread;
class gmMachine;

// What an object of type 0x47 is made from
struct Struct_8015B53C_Data : public Struct_80027AC4 {
    /* 0x78 */ int unk78;
    // How fast it wears out, and how well it works to start with
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    // The names of the objects it works with
    /* 0x84 */ const char* unk84;
    /* 0x88 */ const char* unk88;
    /* 0x8C */ const char* unk8C;
    /* 0x90 */ const char* unk90;
    // The name of the curve its efficiency is shown through
    /* 0x94 */ const char* unk94;
};

// A machine: how well it works (its efficiency), and how worn out it is. Its efficiency drops while
// the object it needs is not working, and while it has not been repaired for some time; it tells
// its script when it stops and starts, and blends its animations by how well it works
class Struct_8015B4D4 : public Struct_80126BF0 {
public:
    // (inlined into the maker; it has no address of its own)
    Struct_8015B4D4() {
        unk1A0 = 0;
        unk1A4 = 0;
        unk1B8 = 0;
        unk1BC = 0;
        unk1C4 = 0;
        unk1C8 = 1.0f;
        unk1CC = 1.0f;
        unk1D0 = 0.0f;
        unk1D4 = 1.0f;
        unk1D8 = -1.0f;
        fn_vt3C();
    }
    virtual ~Struct_8015B4D4();
    // Finds the objects it works with
    virtual bool fn_vt14();
    // Wears it out, and blends its animations
    virtual void fn_vt2C(float dt);
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // The object it hands its work to, and the one it takes its work from (handles)
    /* 0x1A0 */ Struct_80026CAC unk1A0;
    /* 0x1A4 */ Struct_80026CAC unk1A4;
    // The names of those, and of two more objects
    /* 0x1A8 */ const char* unk1A8;
    /* 0x1AC */ const char* unk1AC;
    /* 0x1B0 */ const char* unk1B0;
    /* 0x1B4 */ const char* unk1B4;
    /* 0x1B8 */ Struct_80026CAC unk1B8;
    /* 0x1BC */ Struct_80026CAC unk1BC;
    // How fast it wears out
    /* 0x1C0 */ float unk1C0;
    // The curve its efficiency is shown through
    /* 0x1C4 */ Struct_8002A578* unk1C4;
    // Its efficiency a frame ago and now, the repair it's been given, the efficiency it shows, and
    // the time before it starts wearing out (it's off while this is negative)
    /* 0x1C8 */ float unk1C8;
    /* 0x1CC */ float unk1CC;
    /* 0x1D0 */ float unk1D0;
    /* 0x1D4 */ float unk1D4;
    /* 0x1D8 */ float unk1D8;
};

// Makes the machine part for o from data
Struct_8015B4D4* fn_8015B53C(Struct_80021F3C* o, Struct_8015B53C_Data* data);
// Calls the script function name of the object's script, with the object it was called on
void fn_8015BB08(Struct_8015B4D4* m, const char* name);
// Gives the machine type's functions to the scripts
void fn_8015C3CC(gmMachine* a_machine);

// Defined in unk_8015053C.cpp (its header doesn't declare these):
// calls the object's script function name, with another object (and a number)
void fn_8015A090(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other, const float& f);
// ... with a number
void fn_8015A358(const Struct_80021F3C* o, const char* name, const float& f);
// ... with another object, a vector and three numbers
void fn_8015A5C4(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other, const Struct_80007C74& v,
                 const float& a, const float& b, const float& c);
// Calls the global script function name
void fn_8015A978(const char* name);
// ... with a number and another object
void fn_8015AB48(const Struct_80021F3C* o, const char* name, const int& i, const Struct_80021F3C* other);
// ... with a number and two other objects
void fn_8015AE10(const Struct_80021F3C* o, const char* name, const int& i, const Struct_80021F3C* a, const Struct_80021F3C* b);
// ... with another object, a vector and two numbers
void fn_8015B134(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other, const Struct_80007C74& v,
                 const float& a, const float& b);

#endif
