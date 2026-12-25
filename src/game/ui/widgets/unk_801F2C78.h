#ifndef GAME_UNK_801F2C78_H
#define GAME_UNK_801F2C78_H

#include "game/ui/widgets/unk_801F4F98.h"

// The slider widget (unk_801F2C78.cpp). The names are made up.

// A sprite that shows a value from 0 to 1 by moving an indicator
class Struct_801F2C78 : public Struct_801F4F98 {
public:
    Struct_801F2C78(const Struct_8009A2A8& name);
    virtual ~Struct_801F2C78();
    virtual bool fn_vt0C(Struct_801E890C_Element* e);
    virtual bool fn_vt10();
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt20(Struct_801E8300* dst);
    virtual int fn_vt2C();

    // Sets how the indicator moves
    void fn_801F2EAC(int type);
    // Sets and gets the indicator's widget
    void fn_801F2F48(const Struct_8009A2A8& name);
    const Struct_8009A2A8& fn_801F3080();
    // Changes the value over time
    void fn_801F3244(float value, float time);
    // Where the indicator goes
    void fn_801F3324(Struct_801E8300* indicator, Struct_801F_Size* pos);

    /* 0xA4 */ Struct_8009A2A8 unkA4;  // the indicator's name
    /* 0xA8 */ float unkA8;  // padding
    /* 0xAC */ float unkAC;
    /* 0xB0 */ int unkB0;  // the type: left, right, up or down
    /* 0xB4 */ float unkB4;  // the value it's going to
    /* 0xB8 */ float unkB8;  // the value shown
    /* 0xBC */ float unkBC;  // how fast it changes
    /* 0xC0 */ bool unkC0;  // the indicator was made by it
};

#endif
