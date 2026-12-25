#ifndef GAME_UNK_8015053C_H
#define GAME_UNK_8015053C_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"

// Goo-ladiators: The hook's object (type 0x4A, unk_8015053C.cpp). Placeholder names throughout.

// What the hook's object is made from: the name of the beam it draws, and how long it waits, how
// fast it goes down, up, over and how it speeds up
struct Struct_8015053C_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
};

// The hook's object (type 0x4A): it keeps the beam it draws and makes the hook's part
class Struct_8015053C : public Struct_80027A14 {
public:
    Struct_8015053C(const Struct_80026CAC& h);
    virtual ~Struct_8015053C();
    // Sets it up in world from data (and gives it its part)
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // Frees it (and gives its beam back)
    virtual void fn_vt0C();
    // Its type
    // 0x80150514
    virtual unsigned int fn_vt44() { return 0x4A; }

    // The beam it draws (an index into its resources, then the resource)
    /* 0x70 */ int unk70;
};

#endif
