#ifndef GAME_UNK_802B4950_H
#define GAME_UNK_802B4950_H

#include "engine/util/unk_8009A140.h"
#include "game/system/unk_800C5BDC.h"

// The boot screen (unk_802B4950.cpp; its later functions are in unk_802B4E70.cpp), and the screen
// bases it's built on. The names are made up.

class Struct_802B4E70;
class Struct_802991A4;
class Struct_801F65A4;

// The boot screen: starts the boot module, the renderer and the HUD
class Struct_802B4950 : public Struct_800C8D3C {
public:
    Struct_802B4950();
    virtual ~Struct_802B4950();
    virtual void fn_8002A754();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();
    virtual int fn_vt20();

    /* 0x10 */ Struct_801F65A4* unk10;    // the HUD
    /* 0x14 */ bool unk14;
    /* 0x18 */ Struct_802B4E70* unk18;  // the boot module
    /* 0x1C */ Struct_802991A4* unk1C;  // the renderer
};

#endif
