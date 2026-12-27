#ifndef ENGINE_UNK_8006D004_H
#define ENGINE_UNK_8006D004_H

#include "engine/files/unk_80063AFC.h"
#include "engine/sound/unk_80047788.h"
#include "engine/input/unk_80029550.h"
#include "engine/math/unk_80091848.h"
#include "engine/world/unk_8006E550.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/files/unk_800706E0.h"
#include <dolphin/card.h>

class gmFunctionObject;
class Struct_8005DF84;
class Struct_80021F3C;
class Struct_80029550;
class Struct_8000B700;
struct Struct_80022270_Chunk;
union Struct_80026CAC;

// Compiles a script file (or binds a compiled one) from its size bytes, keeping the function it
// makes (0 if it can't); gives the size back
gmFunctionObject* fn_8006D004(void*, void*, unsigned int size, const char* name,
                              unsigned int* outSize);
// Lets go of a script function that fn_8006D004 kept
bool fn_8006D11C(gmFunctionObject* f);

// A string table's entry: its id (the high half a group), where its text is, how many sound names
// it has and where they are, and a value
struct Struct_8006DBF8 {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned char unk8;
    /* 0x0A */ unsigned short unkA;
    /* 0x0C */ float unkC;
};

// A string table (a .stb file): its entries sorted by id, their text (in 16-bit characters) and
// their sound names
class Struct_8006D244 {
public:
    Struct_8006D244();
    ~Struct_8006D244();
    // The text of id (and its sound names, if waves is given); false if it isn't in the table
    bool fn_8006D2F0(unsigned int id, const unsigned short** text, Struct_8004C728* waves);
    // The text of id and its value
    bool fn_8006D408(unsigned int id, const unsigned short** text, float* value);
    // Loads the table from the file with the given name
    bool fn_8006D494(const char* name);
    // The entry with id (0 if none)
    Struct_8006DBF8* fn_8006DBF8(unsigned int id);

    /* 0x00 */ int unk0;
    /* 0x04 */ unsigned short* unk4;
    /* 0x08 */ char* unk8;
    /* 0x0C */ Struct_8006DBF8* unkC;
};

// A link in the list of loaded string tables
struct Struct_8006DD1C {
    /* 0x00 */ Struct_8006DD1C* unk0;
    /* 0x04 */ Struct_8006DD1C* unk4;
};

// The list's head (pointing at itself when the list is empty)
struct Struct_8006DD1C_Head : public Struct_8006DD1C {
    Struct_8006DD1C_Head() {
        unk0 = this;
        unk4 = this;
    }
    // Lets go of every table (unk_8006DD1C.cpp)
    ~Struct_8006DD1C_Head();
};

// A loaded string table (counted: it's freed when the last user lets go)
struct Struct_8006E47C : public Struct_8006DD1C {
    Struct_8006E47C();
    ~Struct_8006E47C();

    /* 0x08 */ Struct_8009A2A8 unk8;
    /* 0x0C */ Struct_8006D244* unkC;
    /* 0x10 */ int unk10;
};

// The string table list: makes it and frees it
void fn_8006DD1C();
void fn_8006DD54();
// Loads the string table with the given name (or counts another user of it), and lets go of it
bool fn_8006DDC0(const char* name);
bool fn_8006DF34(const char* name);
// The id written "group-number"
bool fn_8006DC58(const char* s, unsigned int* id);
// Copies a 16-bit string (how many characters), and its length
int fn_8006DCBC(unsigned short* out, const unsigned short* s);
int fn_8006DCF8(const unsigned short* s);
// The text (and sound names) of the string "group-number", and of the id; the text and value of
// "group-number"; and the text as an 8-bit string (the name itself if it isn't in a table)
bool fn_8006E018(const char* name, const unsigned short** text, Struct_8004C728* waves);
bool fn_8006E07C(unsigned int id, const unsigned short** text, Struct_8004C728* waves);
bool fn_8006E144(const char* name, const unsigned short** text, float* value);
Struct_8009A2A8 fn_8006E210(const char* name);

// Where a pad's input comes from
class Struct_8006FBB8 {
public:
    // 0x8006FBB8
    virtual ~Struct_8006FBB8() {}
    virtual int fn_vt0C() = 0;
    // Reads the pad on channel chan
    virtual void fn_vt10(int chan, Struct_80029550* pad) = 0;
    // Its status
    virtual int fn_vt14(int chan) = 0;
};

// The four pads, read from a source
class Struct_8006F8C0 : public Struct_8006FB30 {
public:
    Struct_8006F8C0();
    virtual ~Struct_8006F8C0();
    virtual Struct_80029550* fn_vt0C(int chan, unsigned int mask);
    virtual void fn_vt10(int chan, bool on);
    virtual int fn_vt14(int chan);
    virtual bool fn_vt18(int chan, const unsigned char* a, int b);
    // 0x8006FC00
    virtual int fn_vt1C() {
        return 0;
    }
    // 0x8006FC08
    virtual int fn_vt20() {
        return 0;
    }
    virtual void fn_vt24(float dt);

    /* 0x48 */ Struct_80029550 unk48[4];
    /* 0x2E8 */ Struct_8006FBB8* unk2E8;
};

// What the memory card last did: its code (what a caller reads), our result for the card's, and
// the size text of the card's free space
struct Struct_8006FC10_Info {
    Struct_8006FC10_Info() : unk0(0) {}
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ Struct_8009A2A8 unk8;
};

// The memory card: what it's doing (unk4), its step (unk8), the slot, and the save file
class Struct_8006FC10 : public Struct_800706E0 {
public:
    Struct_8006FC10();
    virtual ~Struct_8006FC10();
    virtual void fn_vt0C();
    // Checks the card in slot (straight away)
    virtual int fn_vt10(int slot);
    // Picks the slot
    virtual int fn_vt14(int slot);
    // Starts mounting it
    virtual int fn_vt18();
    virtual int fn_vt1C();
    virtual int fn_vt20();
    virtual int fn_vt24();
    virtual int fn_vt28();
    // Moves what it's doing on a step
    virtual int fn_vt2C(float dt);
    // Where the result is (2 while it's busy)
    virtual int fn_vt30(int* result);
    virtual int fn_vt34();
    virtual int fn_vt38();
    virtual int fn_vt3C();
    virtual int fn_vt40();
    virtual unsigned int fn_vt44();
    virtual int fn_vt48();

    // Starts writing the file name (size bytes from buf), reading it, deleting it, formatting
    // the card, creating it and checking it
    int fn_8006FD04(const char* name, void* buf, int size);
    int fn_8006FD80(const char* name, void* buf, int size);
    int fn_8006FDFC(const char* name);
    int fn_8006FE8C();
    int fn_8006FEC0(const char* name);
    // Starts doing op (false if it's busy)
    bool fn_800704E0(int op);
    // Whether there's a memory card in slot
    int fn_80070520(int slot);
    // Goes on to step next (or stops) after a result
    void fn_80070564(int next, int result, bool final);
    // Our result for a card result
    int fn_8007062C(int result);

    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ bool unk10;
    /* 0x11 */ bool unk11;
    /* 0x14 */ Struct_8006FC10_Info unk14;
    /* 0x20 */ void* unk20;
    /* 0x24 */ CARDFileInfo unk24;
    /* 0x38 */ CARDStat unk38;
    /* 0xA4 */ Struct_8009A2A8 unkA4;
    /* 0xA8 */ void* unkA8;
    /* 0xAC */ int unkAC;
};

// The pads read through the hardware
class Struct_80070790 : public Struct_8006FBB8 {
public:
    Struct_80070790();
    virtual ~Struct_80070790();
    virtual int fn_vt0C();
    virtual void fn_vt10(int chan, Struct_80029550* pad);
    virtual int fn_vt14(int chan);

    // How many pads there are
    /* 0x04 */ int unk4;
};

// Makes the pads' source (the hardware's)
Struct_8006FBB8* fn_80071250();

// Reads the pads, and stops their motors
void fn_800707EC();
void fn_800708B0();
// Sets a pad's sticks from the hardware's
void fn_80070EA8(int chan, Struct_80029550* pad);

#endif
