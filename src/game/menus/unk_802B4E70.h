#ifndef GAME_UNK_802B4E70_H
#define GAME_UNK_802B4E70_H

#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/files/unk_8009EB0C.h"

// The boot module (unk_802B4E70.cpp). The names are made up.

class Struct_801F65A4;
class Struct_802991A4;

// The boot module: waits on the first layout, then on the memory card's
class Struct_802B4E70 : public Struct_8002A6E8 {
public:
    Struct_802B4E70();
    virtual ~Struct_802B4E70();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();
    virtual bool fn_vt24();
    // Whether it's done
    virtual bool fn_vt28();

    // The HUD and the renderer
    Struct_801F65A4* fn_802B5330() const;
    Struct_802991A4* fn_802B5360() const;
    // Whether the HUD's screen has widgets
    bool fn_802B52DC();
    // Moves on to a state
    void fn_802B5388(int state, bool force);
    // The states' steps: whether to move on
    bool fn_802B54E0(float dt);
    bool fn_802B54E8(float dt);

    /* 0x18 */ int unk18;    // the state
    /* 0x1C */ float unk1C;  // how long since a pad was used
    /* 0x20 */ bool unk20;   // whether the font's loaded
    /* 0x21 */ bool unk21;
    /* 0x24 */ class Struct_801E8300* unk24;
    /* 0x28 */ Struct_8009F1C0 unk28;
    /* 0xA0 */ unsigned char unkA0;  // the memory card's state
};

#endif
