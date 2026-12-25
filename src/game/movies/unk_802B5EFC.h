#ifndef GAME_UNK_802B5EFC_H
#define GAME_UNK_802B5EFC_H

#include "engine/animation/unk_8001BE4C.h"
#include "engine/objects/unk_80021BB0.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "game/ui/widgets/unk_8026E824.h"

// The end of the trailer module's script functions, and a widget effect that blinks a widget
// (unk_802B5EFC.cpp and the start of unk_802B603C.cpp). The names are made up.

// Shows and hides a widget in turn
class Struct_802B5EFC : public Struct_801EB0E0 {
public:
    Struct_802B5EFC(Struct_801E8300* w) : Struct_801EB0E0(w) {}
    virtual ~Struct_802B5EFC();
    virtual int fn_vt08();
    virtual int fn_vt0C();
    virtual bool fn_vt10();
    virtual void fn_vt14(float dt);

    // Starts it, switching every period
    void fn_802B5EFC(float period);
    // Shows or hides the widget and stops
    void fn_802B5F84(bool on);

    /* 0x10 */ float unk10;  // the time since the last switch
    /* 0x14 */ float unk14;  // the period
    /* 0x18 */ bool unk18;   // whether the widget's shown
};

#endif
