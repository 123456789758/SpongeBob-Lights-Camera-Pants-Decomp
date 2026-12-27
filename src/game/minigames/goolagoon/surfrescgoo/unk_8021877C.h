#ifndef GAME_UNK_8021877C_H
#define GAME_UNK_8021877C_H

#include "engine/util/unk_8009A140.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/ui/widgets/unk_801EB138.h"

// Surf Resc-Goo: The whirlpool's object (unk_80218B80.cpp), and a widget that switches others on and
// off (unk_8021877C.cpp). The names are made up.

// A widget that shows one of two other widgets
class Struct_8021877C : public Struct_801E8300 {
public:
    Struct_8021877C(const Struct_8009A2A8& name);
    virtual ~Struct_8021877C();
    virtual bool fn_vt20(Struct_801E8300* dst);
    virtual int fn_vt2C();

    // Switches the widgets for b
    void fn_802188A8(bool b);
    // Sets the mode
    void fn_80218A38(int mode);
    // Sets and gets the name of a widget
    void fn_80218AF8(bool selected, bool i, const Struct_8009A2A8& name);
    Struct_8009A2A8* fn_80218B4C(bool selected, bool i);

    /* 0x74 */ int unk74;            // the mode
    /* 0x78 */ bool unk78;           // whether it's on
    /* 0x7C */ Struct_8009A2A8 unk7C[2];  // the widgets shown while off
    /* 0x84 */ Struct_8009A2A8 unk84[2];  // the widgets shown while on
};

// The whirlpool's object
class Struct_80218B80 : public Struct_80021F3C {
public:
    Struct_80218B80(const Struct_80026CAC& h);
    virtual ~Struct_80218B80();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
