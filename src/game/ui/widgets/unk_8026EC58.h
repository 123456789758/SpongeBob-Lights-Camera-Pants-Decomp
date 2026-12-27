#ifndef GAME_UNK_8026EC58_H
#define GAME_UNK_8026EC58_H

#include "game/ui/widgets/unk_8026E824.h"

// The turning, spinning and wobbling effects (unk_8026EC58.cpp). The names are made up.

// Turns a widget to an angle over time
class Struct_8026EC58 : public Struct_801EB0E0 {
public:
    Struct_8026EC58(Struct_801E8300* w) : Struct_801EB0E0(w) {}
    // 0x8026F234
    // Its kind
    virtual int fn_vt08() {
        return 3;
    }
    // 0x8026F23C
    // And sub-kind
    virtual int fn_vt0C() {
        return 2;
    }
    virtual void fn_vt14(float dt);

    // Starts the turn
    void fn_8026EC58(float angle, float time, int mode);

    /* 0x10 */ float unk10;  // the angle it started from
    /* 0x14 */ float unk14;  // and the one it goes to
    /* 0x18 */ float unk18;  // how far along it is (0 to 1)
    /* 0x1C */ float unk1C;  // one over the time it takes
    /* 0x20 */ int unk20;    // the easing
};

// Spins a widget, speeding up or slowing down over time
class Struct_8026ED78 : public Struct_801EB0E0 {
public:
    Struct_8026ED78(Struct_801E8300* w) : Struct_801EB0E0(w)
    {
        unk10 = unkC->unk3C;
        unk18 = 0.0f;
        unk1C = 1.0f;
    }
    // 0x8026F1C0
    // Its kind
    virtual int fn_vt08() {
        return 3;
    }
    // 0x8026F1C8
    // And sub-kind
    virtual int fn_vt0C() {
        return 3;
    }
    // 0x8026F1D0
    // It's held
    virtual bool fn_vt10() {
        return true;
    }
    virtual void fn_vt14(float dt);

    // Changes the speed over time, and stops over time
    void fn_8026ED78(float speed, float time);
    void fn_8026EDE4(float time);

    // The speed it's turning at
    float fn_speed() const { return unk1C < 1.0f ? fn_lerp(unk14, unk18, unk1C) : unk18; }

    /* 0x10 */ float unk10;  // the angle
    /* 0x14 */ float unk14;  // the speed it started from
    /* 0x18 */ float unk18;  // and the one it goes to
    /* 0x1C */ float unk1C;  // how far along the change is (0 to 1)
    /* 0x20 */ float unk20;  // one over the time the change takes
};

// Wobbles a widget about its angle
class Struct_8026EF30 : public Struct_801EB0E0 {
public:
    Struct_8026EF30(Struct_801E8300* w) : Struct_801EB0E0(w)
    {
        unk10 = unkC->unk3C;
        unk1C = 0.0f;
        unk24 = 0.0f;
        unk28 = 1.0f;
        unk14 = 0.0f;
    }
    // 0x8026F140
    // Its kind
    virtual int fn_vt08() {
        return 3;
    }
    // 0x8026F148
    // And sub-kind
    virtual int fn_vt0C() {
        return 4;
    }
    // 0x8026F150
    // It's held
    virtual bool fn_vt10() {
        return true;
    }
    virtual void fn_vt14(float dt);
    // 0x8026F158
    // Puts the widget's angle back
    virtual ~Struct_8026EF30() {
        unkC->unk3C = unk10;
    }

    // Changes the wobble over time, and stops over time
    void fn_8026EF30(float angle, float period, float time);
    void fn_8026EFC8(float time);

    // Makes the values it has reached the ones it changes from
    void fn_settle()
    {
        if (unk28 < 1.0f) {
            unk18 = fn_lerp(unk18, unk1C, unk28);
            unk20 = fn_lerp(unk20, unk24, unk28);
        } else {
            unk18 = unk1C;
            unk20 = unk24;
        }
    }

    /* 0x10 */ float unk10;  // the angle it wobbles about
    /* 0x14 */ float unk14;  // the phase
    /* 0x18 */ float unk18;  // the size it started from
    /* 0x1C */ float unk1C;  // and the one it goes to
    /* 0x20 */ float unk20;  // the frequency it started from
    /* 0x24 */ float unk24;  // and the one it goes to
    /* 0x28 */ float unk28;  // how far along the change is (0 to 1)
    /* 0x2C */ float unk2C;  // one over the time the change takes
};

#endif
