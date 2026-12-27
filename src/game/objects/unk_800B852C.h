#ifndef GAME_UNK_800B852C_H
#define GAME_UNK_800B852C_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80042014.h"

class gmMachine;

// An object that draws text in the world (a line at a time, scrolling up it) from a text file.
// The names are made up.

// What it's made from
struct Struct_800B854C_Data : public Struct_80022270 {
    // The font, and the text file
    /* 0x60 */ const char* unk60;
    /* 0x64 */ const char* unk64;
    // How many lines are shown at once, how many are skipped at the start, how it's aligned
    // (left, centred or right), how fast it scrolls and how big it is
    /* 0x68 */ int unk68;
    /* 0x6C */ int unk6C;
    /* 0x70 */ int unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    // Whether it loops, and whether it's shown at first
    /* 0x7C */ bool unk7C;
    /* 0x7D */ bool unk7D;
};

class Struct_800B854C : public Struct_80021F3C {
public:
    Struct_800B854C(const Struct_80026CAC& h);
    virtual ~Struct_800B854C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x800B9624
    virtual unsigned int fn_vt44() {
        return 0x24;
    }

    // Keeps a copy of a line of the text
    void fn_800B8EBC(const unsigned short* line);

    // The lines of the text (made from the file's text)
    /* 0x70 */ Struct_80009A94<unsigned short*> unk70;
    // How far it's scrolled through a line, and which line is the first shown
    /* 0x80 */ float unk80;
    /* 0x84 */ int unk84;
    // How far the text reaches above and below a line, and how tall a line is
    /* 0x88 */ int unk88;
    /* 0x8C */ int unk8C;
    /* 0x90 */ int unk90;
    // Where it starts, and along which axes it goes
    /* 0x94 */ Struct_80007C74 unk94;
    /* 0xA0 */ Struct_80007C74 unkA0;
    /* 0xAC */ Struct_80007C74 unkAC;
    // How far it's scrolled
    /* 0xB8 */ Struct_80007C74 unkB8;
    // How far a line is
    /* 0xC4 */ Struct_80007C74 unkC4;
    // How big the letters are
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ const char* unkD8;
    /* 0xDC */ const char* unkDC;
    /* 0xE0 */ int unkE0;
    /* 0xE4 */ int unkE4;
    /* 0xE8 */ int unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ bool unkF4;
    /* 0xF5 */ bool unkF5;
    /* 0xF8 */ float unkF8;
    /* 0xFC */ float unkFC;
    /* 0x100 */ float unk100;
    /* 0x104 */ bool unk104;
};

// Called with each line the text wraps to
void fn_800B852C(void* user, const unsigned short* line, int, int, int, bool end);
// Draws the text (called before the object's render part draws)
void fn_800B8F54(Struct_80042090* part);
// Registers the scripts' functions of this unit
void fn_800B9310(gmMachine* a_machine);

#endif
