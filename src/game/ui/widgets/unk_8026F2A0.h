#ifndef GAME_UNK_8026F2A0_H
#define GAME_UNK_8026F2A0_H

#include "game/ui/widgets/unk_8026E824.h"

// The scaling and throbbing effects (unk_8026F2A0.cpp). The names are made up.

// Scales a widget's width and height over time, each on its own
class Struct_8026F2A0 : public Struct_801EB0E0 {
public:
    Struct_8026F2A0(Struct_801E8300* w) : Struct_801EB0E0(w)
    {
        const Struct_801E8300* widget = unkC;
        unk10.unk0 = widget->unk48;
        unk10.unk4 = widget->unk4C;
        unk28 = unk2C = 1.0f;
        unk30 = unk34 = 0.0f;
    }
    // 0x8026FD10
    // Its kind
    virtual int fn_vt08() {
        return 2;
    }
    // 0x8026FD18
    // And sub-kind
    virtual int fn_vt0C() {
        return 5;
    }
    // 0x8026FD20
    // It's held
    virtual bool fn_vt10() {
        return true;
    }
    virtual void fn_vt14(float dt);

    // Scales both, the width and the height
    void fn_8026F2A0(float x, float y, float time, int mode);
    void fn_8026F2E0(float x, float time, int mode);
    void fn_8026F36C(float y, float time, int mode);

    /* 0x10 */ Struct_801F_Size unk10;  // the scale
    /* 0x18 */ float unk18;  // where the change started
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;  // and where it goes
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;  // how far along each is (0 to 1)
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;  // one over the time each takes
    /* 0x34 */ float unk34;
    /* 0x38 */ int unk38;    // the easing of each
    /* 0x3C */ int unk3C;
};

// Throbs a widget's scale between two sizes, the width and height together
class Struct_8026F5F4 : public Struct_801EB0E0 {
public:
    Struct_8026F5F4(Struct_801E8300* w) : Struct_801EB0E0(w)
    {
        const Struct_801E8300* widget = unkC;
        unk10.unk0 = widget->unk48;
        unk10.unk4 = widget->unk4C;
        unk18 = 0.0f;
        unk24 = unk28 = 1.0f;
        unk30 = 0.0f;
        unk34 = 1.0f;
        unk38 = 0.0f;
    }
    // 0x8026FC2C
    // Its kind
    virtual int fn_vt08() {
        return 2;
    }
    // 0x8026FC34
    // And sub-kind
    virtual int fn_vt0C() {
        return 6;
    }
    // 0x8026FC3C
    // It's held
    virtual bool fn_vt10() {
        return true;
    }
    virtual void fn_vt14(float dt);
    // 0x8026FC44
    // Puts the widget's scale back
    virtual ~Struct_8026F5F4() {
        unkC->fn_scaleTo(unk10);
    }

    // Changes the throb over time, and stops over time
    void fn_8026F5F4(float min, float max, float period, float time);
    void fn_8026F6AC(float time);

    // Makes the values it has reached the ones it changes from
    void fn_settle()
    {
        if (unk34 < 1.0f) {
            float t = unk34;
            unk1C = unk1C + t * (unk24 - unk1C);
            unk20 = unk20 + t * (unk28 - unk20);
            unk2C = unk2C + unk34 * (unk30 - unk2C);
        } else {
            unk1C = unk24;
            unk20 = unk28;
            unk2C = unk30;
        }
    }
    // Whether it's going to no throb at all
    bool fn_isRest() const
    {
        if (fabsf(1.0f - unk24) > 0.00001f) {
            return false;
        }
        if (fabsf(1.0f - unk28) > 0.00001f) {
            return false;
        }
        return true;
    }

    /* 0x10 */ Struct_801F_Size unk10;  // the widget's scale
    /* 0x18 */ float unk18;  // the phase
    /* 0x1C */ float unk1C;  // the sizes it started from
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;  // and the ones it goes to
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;  // the frequency it started from
    /* 0x30 */ float unk30;  // and the one it goes to
    /* 0x34 */ float unk34;  // how far along the change is (0 to 1)
    /* 0x38 */ float unk38;  // one over the time the change takes
};

// The same, but the height shrinks as the width grows
class Struct_8026F8C8 : public Struct_801EB0E0 {
public:
    Struct_8026F8C8(Struct_801E8300* w) : Struct_801EB0E0(w)
    {
        const Struct_801E8300* widget = unkC;
        unk10.unk0 = widget->unk48;
        unk10.unk4 = widget->unk4C;
        unk18 = 0.0f;
        unk24 = unk28 = 1.0f;
        unk30 = 0.0f;
        unk34 = 1.0f;
        unk38 = 0.0f;
    }
    // 0x8026FBA4
    // Its kind
    virtual int fn_vt08() {
        return 2;
    }
    // 0x8026FBAC
    // And sub-kind
    virtual int fn_vt0C() {
        return 7;
    }
    // 0x8026FBB4
    // It's held
    virtual bool fn_vt10() {
        return true;
    }
    virtual void fn_vt14(float dt);
    // 0x8026FBBC
    // Puts the widget's scale back
    virtual ~Struct_8026F8C8() {
        unkC->fn_scaleTo(unk10);
    }

    // Changes the throb over time, and stops over time
    void fn_8026F8C8(float min, float max, float period, float time);
    void fn_8026F980(float time);

    // Makes the values it has reached the ones it changes from
    void fn_settle()
    {
        if (unk34 < 1.0f) {
            float t = unk34;
            unk1C = unk1C + t * (unk24 - unk1C);
            unk20 = unk20 + t * (unk28 - unk20);
            unk2C = unk2C + unk34 * (unk30 - unk2C);
        } else {
            unk1C = unk24;
            unk20 = unk28;
            unk2C = unk30;
        }
    }
    // Whether it's going to no throb at all
    bool fn_isRest() const
    {
        if (fabsf(1.0f - unk24) > 0.00001f) {
            return false;
        }
        if (fabsf(1.0f - unk28) > 0.00001f) {
            return false;
        }
        return true;
    }

    /* 0x10 */ Struct_801F_Size unk10;  // the widget's scale
    /* 0x18 */ float unk18;  // the phase
    /* 0x1C */ float unk1C;  // the sizes it started from
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;  // and the ones it goes to
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;  // the frequency it started from
    /* 0x30 */ float unk30;  // and the one it goes to
    /* 0x34 */ float unk34;  // how far along the change is (0 to 1)
    /* 0x38 */ float unk38;  // one over the time the change takes
};

#endif
