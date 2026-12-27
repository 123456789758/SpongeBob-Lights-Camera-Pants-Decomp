#ifndef GAME_UNK_800D4A20_H
#define GAME_UNK_800D4A20_H

#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/util/unk_8009A140.h"

// The flash movies (unk_800D4A20.cpp): a movie being played, the system that runs them and the
// scripts' functions for them. Placeholder names throughout.

class gmMachine;
class gmUserObject;
struct Struct_8037A5E4;

// A flash movie being played: its file (a resource), the player of it, the user object the scripts
// have for it, and whether it's started, shown or dead
class Struct_800D4C4C : public Struct_80008A8C {
public:
    Struct_800D4C4C();
    ~Struct_800D4C4C();
    // Sends the scripts' signal that it's gone
    void fn_800D4E20();
    // Makes its player when its file has loaded (false if it can't)
    bool fn_800D4F3C();
    // Starts it playing, the first time
    void fn_800D4BE0();
    // Steps it on, and draws it
    bool fn_800D4D2C(float dt);
    // The player of it (0 until its file has loaded)
    Struct_8037A5E4* fn_flash() { return static_cast<Struct_8037A5E4*>(unk10); }
    // The files it loads by itself
    Struct_80009A94<Struct_8006477C_Item>& fn_files() { return unk74; }
    // Loads the file name by itself. Inlined everywhere, so the name is ours
    void fn_load(const char* name) {
        Struct_8006477C_Item item = {0, 10};
        item.unk0 = name;
        fn_files().fn_80009A94(item);
        unk68.unk0 = "";
        unk68.unk8 = unk74.unk0;
        unk68.unk4 = unk74.unk4;
        unk18.fn_80064964(&unk68);
        unk54.fn_80064490(&unk18);
        unk54.fn_80064504();
    }

    /* 0x08 */ Struct_8009A2A8 unk8;
    /* 0x0C */ bool unkC;
    /* 0x0D */ bool unkD;
    /* 0x0E */ bool unkE;
    /* 0x10 */ void* unk10;
    /* 0x14 */ gmUserObject* unk14;
    /* 0x18 */ Struct_8006477C unk18;
    /* 0x54 */ Struct_8006440C unk54;
    /* 0x68 */ Struct_8006477C_Desc unk68;
    /* 0x74 */ Struct_80009A94<Struct_8006477C_Item> unk74;
};

// The flash system: the movies playing (a system run each frame)
class Struct_800D5114 : public Struct_8002A6E8 {
public:
    Struct_800D5114();
    virtual ~Struct_800D5114();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();
    // Makes a movie of a file, and frees every movie
    Struct_800D4C4C* fn_800D54CC(const char* name);
    void fn_800D568C();
    // Whether any movie is shown
    bool fn_800D57D8();

    /* 0x18 */ Struct_80068FE4 unk18;
};

// Adds the flash file type to the player's data (with its loader and what frees it)
void fn_800D4B98();
// Adds the scripts' flash functions and type to a_machine
void fn_800D5D7C(gmMachine* a_machine);
// Marks what a flash movie's user object keeps (for the scripts' garbage collector)
void fn_800D5E00(gmMachine* a_machine, gmUserObject* a_object, unsigned int a_mark);

#endif
