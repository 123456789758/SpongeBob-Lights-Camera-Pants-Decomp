#ifndef GAME_UNK_8026EC58_H
#define GAME_UNK_8026EC58_H

#include "game/ui/widgets/unk_8026E824.h"

// The turning, spinning and wobbling effects (unk_8026EC58.cpp). The names are made up.

// Turns a widget to an angle over time
class Struct_8026EC58 : public Struct_801EB0E0 {
public:
    // NON-MATCHING: first draft
    Struct_8026EC58(Struct_801E8300* w) : Struct_801EB0E0(w) {}
    virtual int fn_vt08();
    virtual int fn_vt0C();
    virtual void fn_vt14(float dt);
    virtual ~Struct_8026EC58();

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
        // NON-MATCHING: first draft
        unk10 = unkC->unk3C;
        unk18 = 0.0f;
        unk1C = 1.0f;
    }
    virtual int fn_vt08();
    virtual int fn_vt0C();
    virtual bool fn_vt10();
    virtual void fn_vt14(float dt);
    virtual ~Struct_8026ED78();

    // Changes the speed over time, and stops over time
    void fn_8026ED78(float speed, float time);
    void fn_8026EDE4(float time);

    // NON-MATCHING: first draft
    // The speed it's turning at
    float fn_speed() const { return unk1C < 1.0f ? unk14 + unk1C * (unk18 - unk14) : unk18; }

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
        // NON-MATCHING: first draft
        unk10 = unkC->unk3C;
        unk1C = 0.0f;
        unk24 = 0.0f;
        unk28 = 1.0f;
        unk14 = 0.0f;
    }
    virtual int fn_vt08();
    virtual int fn_vt0C();
    virtual bool fn_vt10();
    virtual void fn_vt14(float dt);
    virtual ~Struct_8026EF30();

    // Changes the wobble over time, and stops over time
    void fn_8026EF30(float angle, float period, float time);
    void fn_8026EFC8(float time);

    // Makes the values it has reached the ones it changes from
    void fn_settle()
    {
        // NON-MATCHING: first draft
        if (unk28 < 1.0f) {
            unk18 = unk18 + unk28 * (unk1C - unk18);
            unk20 = unk20 + unk28 * (unk24 - unk20);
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
