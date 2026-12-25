#ifndef GAME_UNK_8014A890_H
#define GAME_UNK_8014A890_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/util/unk_8009A140.h"

// Flingin' & Swingin': An anchor (type 0x42, unk_8014A890.cpp). Placeholder names throughout.

// What an anchor is made from: the name of its list of anchors, a number that matters when it's
// above 0, another name, and the name of the animation it starts with
struct Struct_8014A890_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
    /* 0x7C */ int unk7C;
    /* 0x80 */ const char* unk80;
    /* 0x84 */ const char* unk84;
};

// The anchor: it puts itself on the list of anchors it names, and plays its animation
class Struct_8014A890 : public Struct_80027A14 {
public:
    Struct_8014A890(const Struct_80026CAC& h);
    virtual ~Struct_8014A890();
    // Sets it up in world from data (and gives it its part)
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // Puts itself on its list of anchors, and plays its animation
    virtual void fn_vt0C();
    // Its type
    // 0x8014AAC0
    virtual unsigned int fn_vt44() { return 0x42; }

    // What it keeps of its data: its list's name, whether the number was above 0, and the two names
    /* 0x70 */ Struct_8009A2A8 unk70;
    /* 0x74 */ bool unk74;
    /* 0x78 */ Struct_8009A2A8 unk78;
    /* 0x7C */ Struct_8009A2A8 unk7C;
    // Its list of anchors
    /* 0x80 */ Struct_80026CAC unk80;
};

#endif
