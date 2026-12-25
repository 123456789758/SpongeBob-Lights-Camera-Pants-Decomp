#ifndef GAME_UNK_801EB138_H
#define GAME_UNK_801EB138_H

#include <new>
#include "engine/unk_types.h"
#include "engine/util/unk_8009A140.h"
#include "engine/files/unk_8009EB0C.h"

// The screens' widgets (unk_801EB138.cpp has most of the base widget's code and its script
// functions). The names are made up.

class gmMachine;
class gmThread;
class gmUserObject;
struct RwMatrix;
// The screens are in unk_801E1008.h
class Struct_801E1A2C;
class Struct_801E8300;

// The script type of the widgets
typedef int gmType;  // as gmVariable.h has it
extern gmType lbl_804E6A68;

// A colour, a byte a part
#pragma cpp_extensions on
union Struct_801F_Color {
    Struct_801F_Color& operator=(const Struct_801F_Color& c) {
        // NON-MATCHING: first draft
        rgba = c.rgba;
        return *this;
    }

    struct {
        /* 0x00 */ unsigned char unk0;
        /* 0x01 */ unsigned char unk1;
        /* 0x02 */ unsigned char unk2;
        /* 0x03 */ unsigned char unk3;
    };
    /* 0x00 */ unsigned int rgba;
};
#pragma cpp_extensions reset

// A pair of floats (a size, a position or a texture coordinate)
struct Struct_801F_Size {
    // 0x801F6598
    Struct_801F_Size() {}
    // NON-MATCHING: first draft
    Struct_801F_Size(float x, float y) : unk0(x), unk4(y) {}

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
};

// A growable array of floats (a widget's parameters as read from its file)
struct Struct_801EAF40 {
    Struct_801EAF40() {
        // NON-MATCHING: first draft
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    // NON-MATCHING: first draft
    ~Struct_801EAF40() { fn_801EAF40(); }

    void fn_add(float v) {
        // NON-MATCHING: first draft
        if (unk4 >= unk8) {
            fn_801EAFD8(unk4 + 1, false);
        }
        new (unk0 + unk4) float(v);
        unk4++;
    }

    // Frees the entries
    void fn_801EAF40();
    // Grows the capacity to at least n
    void fn_801EAFD8(unsigned int n, bool);

    /* 0x00 */ float* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

// A widget's growable array of its children
struct Struct_801EAE78 {
    Struct_801EAE78() {
        // NON-MATCHING: first draft
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }

    // NON-MATCHING: first draft
    ~Struct_801EAE78() {
        if (unk0 != 0) {
            operator delete[](unk0);
        }
    }

    void fn_add(Struct_801E8300* w) {
        // NON-MATCHING: first draft
        if (unk4 >= unk8) {
            fn_801E2CA8(unk4 + 1, false);
        }
        unk0[unk4++] = w;
    }
    // The index of the last w (-1 if none)
    unsigned int fn_find(Struct_801E8300* w) const {
        // NON-MATCHING: first draft
        if (unk4 == 0) {
            return -1;
        }
        unsigned int i = unk4 - 1;
        do {
            if (unk0[i] == w) {
                return i;
            }
        } while (i-- != 0);
        return -1;
    }
    // Takes out the i'th entry, keeping the rest in order (if there is one)
    void fn_eraseOrdered(unsigned int i) {
        // NON-MATCHING: first draft
        if (i < unk4) {
            memmove(&unk0[i], &unk0[i + 1], (unk4 - (i + 1)) * sizeof(Struct_801E8300*));
            unk4--;
        }
    }
    // Takes out the last w (false if there is none)
    bool fn_remove(Struct_801E8300* w) {
        // NON-MATCHING: first draft
        unsigned int i = fn_find(w);
        if (i != -1) {
            fn_eraseOrdered(i);
            return true;
        }
        return false;
    }
    void fn_free() {
        // NON-MATCHING: first draft
        if (unk0 != 0) {
            operator delete[](unk0);
            unk0 = 0;
        }
        unk8 = 0;
        unk4 = 0;
    }

    // Sets the count
    void fn_801EAE78(unsigned int n);
    // Empties it
    void fn_801EAEC4();
    // The count
    unsigned int fn_801EAF0C() const;
    // The i'th entry
    Struct_801E8300** fn_801EAF14(int i);
    // Grows the capacity to at least n (defined in unk_801E1008.cpp)
    void fn_801E2CA8(unsigned int n, bool);

    /* 0x00 */ Struct_801E8300** unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

// An effect running on a widget (a fade, a throb, ...)
class Struct_801EB0E0 : public Struct_80008A8C {
public:
    Struct_801EB0E0() {}
    // NON-MATCHING: first draft
    Struct_801EB0E0(Struct_801E8300* w) : unkC(w) {}
    // Its kind, and its sub-kind
    virtual int fn_vt08() = 0;
    virtual int fn_vt0C() = 0;
    virtual bool fn_vt10();
    virtual void fn_vt14(float dt) = 0;
    // 0x801EB0E0
    virtual ~Struct_801EB0E0() {}

    /* 0x0C */ Struct_801E8300* unkC;
};

// A node of a screen's file: an element with its attributes
struct Struct_801E890C_Element {
    /* 0x00 */ int unk0[2];
    /* 0x08 */ Struct_8009EB0C unk8;
};

// A widget (its ctor and most of its inline virtuals are in unk_801E8300.cpp)
class Struct_801E8300 {
public:
    // defined in unk_801E8300.cpp
    Struct_801E8300(const Struct_8009A2A8& name);
    virtual ~Struct_801E8300();
    // Sets it up from its element of a screen's file
    virtual bool fn_vt0C(Struct_801E890C_Element* e);
    virtual bool fn_vt10();
    // Steps it on by dt, draws it and releases it
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18(RwMatrix* m, unsigned int depth);
    virtual bool fn_vt1C();
    // Copies it onto dst
    virtual bool fn_vt20(Struct_801E8300* dst);
    virtual void fn_vt24(const Struct_801F_Size* size);
    virtual void fn_vt28(bool visible);
    // Its type
    virtual int fn_vt2C();
    virtual void fn_vt30(Struct_801E1A2C* screen);
    virtual bool fn_vt34();
    // Adds, takes out (by name or widget) and takes out every child
    virtual bool fn_vt38(Struct_801E8300* child);
    virtual bool fn_vt3C(const Struct_8009A2A8& name);
    virtual bool fn_vt40(Struct_801E8300* child);
    virtual bool fn_vt44();
    // Whether it has a parent, and clearing and setting it
    virtual bool fn_vt48();
    virtual void fn_vt4C();
    virtual void fn_vt50(Struct_801E8300* parent);

    // Its alpha with its parents' and its screen's
    float fn_801EA3AC();
    void fn_801EA708();
    void fn_801EA738();
    void fn_801EAACC(bool a, bool b);
    Struct_801E8300* fn_801EAAD8(const Struct_8009A2A8& name);
    Struct_801E8300* fn_801EAB6C(int i);
    Struct_801EB0E0* fn_801EAB98(int kind);
    bool fn_801EAC38(int kind);
    void fn_801EACD8(int kind);
    void fn_801EAD84();
    gmUserObject* fn_801EAE0C();
    void fn_801EAE5C();
    Struct_801E1A2C* fn_801EAF24() const;

    // defined in unk_801E8300.cpp
    bool fn_801E8BAC(Struct_8009EB0C* attributes, const Struct_8009A2A8& name, Struct_801EAF40* out);
    void fn_801E8538(bool children);
    void fn_801E8CDC(float alpha, float time);
    void fn_801E8E20(const Struct_801F_Color* color, float time);
    void fn_801E8F3C(float x, float y, float time, int mode);
    void fn_801E9090(float angle, float time, int mode);
    void fn_801E91C0(float speed, float time);
    void fn_801E930C(float time);
    void fn_801E9428(float angle, float period, float time);
    void fn_801E9594(float time);
    void fn_801E96B8(float x, float y, float time, int mode);
    void fn_801E9830(float x, float time, int mode);
    void fn_801E99A4(float y, float time, int mode);
    void fn_801E9B18(float min, float max, float period, float time);
    void fn_801E9C80(float time);
    void fn_801E9DB4(float min, float max, float period, float time);
    void fn_801E9F1C(float time);
    void fn_801EA050(float period);
    void fn_801EA134(bool on);
    void fn_801EA248(int justify);
    // defined in unk_80262F40.cpp
    void fn_8026377C();
    void fn_80263808();

    // Moves it, colours it, fades it and scales it, stopping the effects that do the same
    void fn_setPosition(float x, float y) {
        // NON-MATCHING: first draft
        fn_801EACD8(4);
        unk24 = x;
        unk28 = y;
        unk2C = x;
        unk30 = y;
    }
    // Sets where it goes in its parent's size, without moving it there
    void fn_setOffset(float x, float y) {
        unk34 = x;
        unk38 = y;
    }
    void fn_setColor(const Struct_801F_Color& color) {
        // NON-MATCHING: first draft
        fn_801EACD8(1);
        unk50 = color;
    }
    void fn_setAlpha(float alpha);
    // Whether it's a sprite
    bool fn_isSprite() {
        // NON-MATCHING: first draft
        return fn_vt2C() == 1 ? true : false;
    }
    // Its colour, and colouring, moving and scaling it with its effects left running (for the
    // effects themselves)
    // NON-MATCHING: first draft
    Struct_801F_Color fn_color() const { return unk50; }
    void fn_recolor(Struct_801F_Color color) {
        // NON-MATCHING: first draft
        unk50 = color;
    }
    void fn_moveTo(float x, float y) {
        // NON-MATCHING: first draft
        unk24 = x;
        unk28 = y;
    }
    void fn_moveTo(const Struct_801F_Size& p) {
        // NON-MATCHING: first draft
        unk24 = p.unk0;
        unk28 = p.unk4;
    }
    void fn_scaleTo(float x, float y) {
        // NON-MATCHING: first draft
        unk48 = x;
        unk4C = y;
    }
    void fn_scaleTo(const Struct_801F_Size& scale) {
        // NON-MATCHING: first draft
        unk48 = scale.unk0;
        unk4C = scale.unk4;
    }
    void fn_setScale(float x, float y) {
        // NON-MATCHING: first draft
        fn_801EACD8(2);
        unk48 = x;
        unk4C = y;
    }

    /* 0x04 */ Struct_801E1A2C* unk4;
    /* 0x08 */ Struct_801E8300* unk8;  // its parent
    /* 0x0C */ Struct_801EAE78 unkC;  // its children
    /* 0x1C */ gmUserObject* unk1C;
    /* 0x20 */ Struct_8009A2A8 unk20;  // its name
    /* 0x24 */ float unk24;  // position
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;  // the parent's anchor point
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;  // rotation
    /* 0x40 */ Struct_801F_Size unk40;  // size
    /* 0x48 */ float unk48;  // scale
    /* 0x4C */ float unk4C;
    /* 0x50 */ Struct_801F_Color unk50;
    /* 0x54 */ float unk54;  // alpha
    /* 0x58 */ float unk58;  // fade
    /* 0x5C */ Struct_80008A8C unk5C;  // the effects
    /* 0x64 */ int unk64;  // loading state
    /* 0x68 */ int unk68;  // justification
    /* 0x6C */ bool unk6C;  // disabled
    /* 0x6D */ bool unk6D;  // visible
    /* 0x6E */ bool unk6E;  // uses its layout
    /* 0x6F */ bool unk6F;
    /* 0x70 */ bool unk70;
    /* 0x71 */ bool unk71;  // positioned relative to its parent
    /* 0x72 */ bool unk72;  // rotated relative to its parent
    /* 0x73 */ bool unk73;
};

// Sets the parent's point that widget hangs from
inline void fn_setAnchor(Struct_801E8300* widget, float x, float y) {
    widget->unk34 = x;
    widget->unk38 = y;
}

// Registers the widgets' script type and functions
void fn_801F2AC8(gmMachine* a_machine);

#endif
