#ifndef GAME_UNK_80212DD4_H
#define GAME_UNK_80212DD4_H

#include "game/ui/widgets/unk_801EB138.h"
#include "engine/objects/unk_80021BB0.h"

// A widget that shows an object's model on a screen (unk_80212DD4.cpp; some of its functions are
// in unk_802137A4.cpp): it puts the object where the widget is, turned and offset as set, and can
// spin it. The names are made up.

class Struct_80212DD4 : public Struct_801E8300 {
public:
    Struct_80212DD4(const Struct_8009A2A8& name);
    virtual ~Struct_80212DD4();
    virtual bool fn_vt10();
    // Steps it on by dt
    virtual bool fn_vt14(float dt);
    // Draws it
    virtual bool fn_vt18(RwMatrixTag* m, unsigned int depth);
    // Releases it
    virtual bool fn_vt1C();
    // Copies it onto dst
    virtual bool fn_vt20(Struct_801E8300* dst);
    // Its type
    virtual int fn_vt2C();

    // Sets the object shown, its offset, its rotation and how fast it turns
    void fn_8021370C(const Struct_80026CAC& h);
    void fn_8021376C(float x, float y, float z);
    void fn_8021377C(float x, float y, float z);
    void fn_8021378C(float x, float y, float z);

    /* 0x74 */ Struct_80026CAC unk74;  // the object
    /* 0x78 */ Struct_80007C74 unk78;  // offset
    /* 0x84 */ Struct_80007C74 unk84;  // rotation
    /* 0x90 */ Struct_80007C74 unk90;  // spin
};

#endif
